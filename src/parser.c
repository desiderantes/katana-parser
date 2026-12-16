/*
 * Copyright © 2015 QFish <im@qfi.sh>
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 * Author: QFish <im@qfi.sh>
 */

#include <assert.h>
#include <limits.h>
#include <stdarg.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "katana.h"
#include "selector.h"
#include "katana.tab.h"
#include "parser.h"
#include "tokenizer.h"

#include "foundation.h"

//#undef	assert
//#define assert(x)

#define KATANA_PARSER_STRING(literal) { literal, sizeof(literal) - 1, 0 }

extern int katanaparse (void *scanner, struct KatanaInternalParser *parser);

static KatanaOutput *katana_parse_buffer(yyconst char*bytes,
                                         size_t len,
                                         KatanaParserMode mode,
                                         size_t prefix_len);

static KatanaOutput *katana_parse_fragment (const char *prefix,
                                            size_t pre_len,
                                            const char *string,
                                            size_t str_len,
                                            KatanaParserMode mode);

static const char *katana_stringify_value_list(KatanaParser * parser, KatanaArray * value_list);
static void katana_stringify_value_into(KatanaParser * parser, KatanaValue * value, KatanaParserString * buffer);

typedef struct {
    KatanaArena *arena;
    KatanaOutput output;
} KatanaOutputBox;

static void output_init (KatanaParser *parser, KatanaParserMode mode, KatanaArena *arena) {
    KatanaOutputBox *box = katana_parser_allocate(parser, sizeof(KatanaOutputBox));
    box->arena = arena;
    KatanaOutput *output = &box->output;
    memset(output, 0, sizeof(KatanaOutput));
    output->stylesheet = katana_new_stylesheet(parser);
    output->mode = mode;
    katana_array_init(parser, 0, &output->errors);
    katana_array_init(parser, 0, &output->comments);
    parser->output = output;
}

void katana_destroy_output (KatanaOutput *output) {
    if (nullptr == output)
        return;

    KatanaOutputBox *box = (KatanaOutputBox *) ((char *) output - offsetof(KatanaOutputBox, output));
    KatanaArena *arena = box->arena;
    katana_arena_destroy(arena);
}


static const KatanaParserString kKatanaParserModePrefixs[] = {
    KATANA_PARSER_STRING(""),
    KATANA_PARSER_STRING("@-internal-rule "), // 16
    KATANA_PARSER_STRING("@-internal-keyframe-rule "), // 25
    KATANA_PARSER_STRING("@-internal-keyframe-key-list "), // 29
    KATANA_PARSER_STRING("@-internal-media-list "), // 22
    KATANA_PARSER_STRING("@-internal-value "), // 17
    KATANA_PARSER_STRING("@-internal-selector "), // 20
    KATANA_PARSER_STRING("@-internal-decls "), // 17
    KATANA_PARSER_STRING("@-internal-decl "), // 16
};

static_assert(sizeof(kKatanaParserModePrefixs) / sizeof(kKatanaParserModePrefixs[0]) ==
              KatanaParserModeDeclaration + 1);

KatanaOutput *katana_parse (const char *str, size_t len, KatanaParserMode mode) {
    if (nullptr == str)
        return nullptr;

    switch (mode) {
        case KatanaParserModeStylesheet:
            return katana_parse_buffer((yyconst char *)
            str, len, mode, 0);
        case KatanaParserModeRule:
        case KatanaParserModeKeyframeRule:
        case KatanaParserModeKeyframeKeyList:
        case KatanaParserModeMediaList:
        case KatanaParserModeValue:
        case KatanaParserModeSelector:
        case KatanaParserModeDeclarationList:
        case KatanaParserModeDeclaration: {
            KatanaParserString prefix = kKatanaParserModePrefixs[mode];
            return katana_parse_fragment(prefix.data, prefix.length, str, len, mode);
        }
        default:
            return nullptr;
    }
}

KatanaOutput *katana_parse_string (const char *str, KatanaParserMode mode) {
    if (nullptr == str)
        return nullptr;
    return katana_parse(str, strlen(str), mode);
}

KatanaOutput *katana_parse_in (FILE *fp) {
    if (nullptr == fp)
        return nullptr;

    size_t capacity = 4096;
    size_t length = 0;
    char *buffer = malloc(capacity);
    if (nullptr == buffer) {
        return nullptr;
    }

    for (;;) {
        if (length == capacity) {
            size_t new_capacity;
            if (ckd_mul(&new_capacity, capacity, 2)) {
                free(buffer);
                return nullptr;
            }
            char *resized = realloc(buffer, new_capacity);
            if (nullptr == resized) {
                free(buffer);
                return nullptr;
            }
            buffer = resized;
            capacity = new_capacity;
        }
        size_t n = fread(buffer + length, 1, capacity - length, fp);
        length += n;
        if (length > (size_t) INT_MAX) {
            free(buffer);
            return nullptr;
        }
        if (n == 0) {
            if (ferror(fp)) {
                free(buffer);
                return nullptr;
            }
            break;
        }
    }

    KatanaOutput *output = katana_parse_buffer(buffer, length, KatanaParserModeStylesheet, 0);
    free(buffer);
    return output;
}


static KatanaOutput *katana_parse_fragment (const char *prefix,
                                            size_t pre_len,
                                            const char *str,
                                            size_t str_len,
                                            KatanaParserMode mode) {
    size_t content_len;
    size_t alloc_len;
    if (ckd_add(&content_len, pre_len, str_len) || ckd_add(&alloc_len, content_len, 1))
        return nullptr;
    char *source = malloc(alloc_len);
    if (source == nullptr)
        return nullptr;
    if (pre_len > 0 && nullptr != prefix)
        memcpy(source, prefix, pre_len);
    if (str_len > 0 && nullptr != str)
        memcpy(source + pre_len, str, str_len);
    source[content_len] = '\0';
    KatanaOutput *output = katana_parse_buffer(source, content_len, mode, pre_len);
    free(source);
    return output;
}

static char *katana_preprocess_css_input (const char *bytes,
                                          size_t len,
                                          size_t prefix_len,
                                          size_t *out_len) {
    size_t body_start = prefix_len;
    bool has_bom = (len - body_start >= 3 &&
                    (unsigned char) bytes[body_start] == 0xEF &&
                    (unsigned char) bytes[body_start + 1] == 0xBB &&
                    (unsigned char) bytes[body_start + 2] == 0xBF);
    if (has_bom) {
        body_start += 3;
    }

    bool needs_preprocess = has_bom;
    if (!needs_preprocess) {
        for (size_t i = body_start; i < len; ++i) {
            unsigned char c = (unsigned char) bytes[i];
            if (c == '\0' || c == '\r' || c == '\f') {
                needs_preprocess = true;
                break;
            }
        }
    }
    if (!needs_preprocess) {
        *out_len = len;
        return nullptr;
    }

    size_t body_len = len - body_start;
    size_t scaled_body;
    size_t cap;
    if (ckd_mul(&scaled_body, body_len, 3) || ckd_add(&cap, prefix_len, scaled_body) || ckd_add(&cap, cap, 1)) {
        *out_len = 0;
        return nullptr;
    }
    char *buf = malloc(cap);
    if (nullptr == buf) {
        *out_len = 0;
        return nullptr;
    }

    size_t pos = 0;
    if (prefix_len > 0) {
        memcpy(buf, bytes, prefix_len);
        pos = prefix_len;
    }
    for (size_t i = body_start; i < len; ++i) {
        unsigned char c = (unsigned char) bytes[i];
        if (c == '\r') {
            if (i + 1 < len && bytes[i + 1] == '\n')
                ++i;
            buf[pos++] = '\n';
        } else if (c == '\f') {
            buf[pos++] = '\n';
        } else if (c == '\0') {
            buf[pos++] = (char) 0xEF;
            buf[pos++] = (char) 0xBF;
            buf[pos++] = (char) 0xBD;
        } else {
            buf[pos++] = (char) c;
        }
    }
    buf[pos] = '\0';
    *out_len = pos;
    return buf;
}

static KatanaOutput *katana_parse_buffer(yyconst char*bytes,
                                         size_t len,
                                         KatanaParserMode mode,
                                         size_t prefix_len) {
    if (nullptr == bytes || len > (size_t) INT_MAX || prefix_len > (size_t) INT_MAX)
        return nullptr;

    size_t scan_len = len;
    char *preprocessed = katana_preprocess_css_input(bytes, len, prefix_len, &scan_len);
    if (scan_len > (size_t) INT_MAX) {
        free(preprocessed);
        return nullptr;
    }

    yyscan_t scanner;
    if (katanalex_init(&scanner)) {
        free(preprocessed);
        return nullptr;
    }

    int start_col = 1 - (int) prefix_len;
    katana_scan_bytes(preprocessed != nullptr ? preprocessed : bytes, (int) scan_len, scanner);
    free(preprocessed);
    katanaset_lineno(1, scanner);
    katanaset_column(start_col, scanner);

    KatanaArena *arena = katana_arena_create();
    KatanaArena *scratch = katana_arena_create();
    if (nullptr == arena || nullptr == scratch) {
        katana_arena_destroy(scratch);
        katana_arena_destroy(arena);
        katanalex_destroy(scanner);
        return nullptr;
    }

    KatanaParser parser = {};
    parser.arena = arena;
    parser.scratch = scratch;
    parser.scanner = &scanner;
    parser.default_namespace = kKatanaAsteriskString;
    parser.parsed_declarations = katana_new_array(&parser);
    parser.parsed_nested_rules = katana_new_array(&parser);
    parser.decl_stack = katana_new_array(&parser);
    parser.nested_rule_stack = katana_new_array(&parser);
#if KATANA_PARSER_DEBUG
    parser.parsed_selectors = katana_new_array(&parser);
#endif // #if KATANA_PARSER_DEBUG
    parser.cursor_line = 1;
    parser.cursor_column = start_col;
    parser.position = katana_parser_allocate(&parser, sizeof(KatanaSourcePosition));
    output_init(&parser, mode, arena);
    katanaparse(scanner, &parser);
    katanalex_destroy(scanner);
    parser.scanner = nullptr;
    parser.scratch = nullptr;
    katana_arena_destroy(scratch);
    return parser.output;
}


void katana_parse_internal_rule (KatanaParser *parser, KatanaRule *e) {
    parser->output->rule = e;
}

void katana_parse_internal_keyframe_rule (KatanaParser *parser, KatanaKeyframe *e) {
    parser->output->keyframe = e;
}

void katana_parse_internal_keyframe_key_list (KatanaParser *parser, KatanaArray *e) {
    parser->output->keyframe_keys = e;
}

void katana_parse_internal_value (KatanaParser *parser, KatanaArray *e) {
    parser->output->values = e;
}

void katana_parse_internal_media_list (KatanaParser *parser, KatanaArray *e) {
    parser->output->medias = e;
}

void katana_flush_internal_declarations (KatanaParser *parser) {
    if (nullptr == parser->output->declarations) {
        parser->output->declarations = katana_new_array(parser);
    }
    if (nullptr != parser->parsed_declarations) {
        for (size_t i = 0; i < parser->parsed_declarations->length; ++i) {
            katana_array_add(parser, parser->parsed_declarations->data[i], parser->output->declarations);
        }
        parser->parsed_declarations->length = 0;
    }
}

void katana_parse_internal_declaration_list (KatanaParser *parser, bool e) {
    (void) e;
    katana_flush_internal_declarations(parser);
}

void katana_parse_internal_declaration (KatanaParser *parser, bool ok) {
    if (ok && nullptr != parser->parsed_declarations && parser->parsed_declarations->length > 0) {
        parser->output->declaration = parser->parsed_declarations->data[0];
        parser->parsed_declarations->length = 0;
    }
}

void katana_parse_internal_selector (KatanaParser *parser, KatanaArray *e) {
    if (nullptr != e) {
        for (size_t i = 0; i < e->length; ++i) {
            KatanaSelector *sel = e->data[i];
            if (nullptr != sel) {
                sel->specificity = katana_calc_specificity_for_selector(sel);
            }
        }
    }
    parser->output->selectors = e;
}


KatanaArray *katana_new_array (KatanaParser *parser) {
    KatanaArray *array = katana_parser_allocate(parser, sizeof(KatanaArray));
    katana_array_init(parser, 0, array);
    return array;
}

KatanaStylesheet *katana_new_stylesheet (KatanaParser *parser) {
    KatanaStylesheet *stylesheet =
            katana_parser_allocate(parser, sizeof(KatanaStylesheet));
    stylesheet->encoding = nullptr;
    katana_array_init(parser, 0, &stylesheet->rules);
    katana_array_init(parser, 0, &stylesheet->imports);
    katana_array_init(parser, 0, &stylesheet->namespaces);
    return stylesheet;
}

KatanaRule *katana_new_unknown_rule (KatanaParser *parser, KatanaParserString *name) {
    KatanaRule *rule = katana_parser_allocate(parser, sizeof(KatanaRule));
    rule->name = katana_string_to_characters(parser, name);
    rule->type = KatanaRuleUnknown;
    return rule;
}

void katana_push_style_body (KatanaParser *parser) {
    katana_array_add(parser, parser->parsed_declarations, parser->decl_stack);
    katana_array_add(parser, parser->parsed_nested_rules, parser->nested_rule_stack);
    parser->parsed_declarations = katana_new_array(parser);
    parser->parsed_nested_rules = katana_new_array(parser);
}

void katana_pop_style_body (KatanaParser *parser, KatanaArray **out_decls, KatanaArray **out_rules) {
    if (nullptr != out_decls)
        *out_decls = parser->parsed_declarations;
    if (nullptr != out_rules)
        *out_rules = parser->parsed_nested_rules;

    if (nullptr != parser->decl_stack && parser->decl_stack->length > 0) {
        parser->parsed_declarations = parser->decl_stack->data[--parser->decl_stack->length];
    } else {
        parser->parsed_declarations = katana_new_array(parser);
    }

    if (nullptr != parser->nested_rule_stack && parser->nested_rule_stack->length > 0) {
        parser->parsed_nested_rules = parser->nested_rule_stack->data[--parser->nested_rule_stack->length];
    } else {
        parser->parsed_nested_rules = katana_new_array(parser);
    }
}

void katana_add_nested_rule (KatanaParser *parser, KatanaRule *rule) {
    if (nullptr != rule && nullptr != parser->parsed_nested_rules) {
        katana_array_add(parser, rule, parser->parsed_nested_rules);
    }
}

KatanaSelector *katana_prepend_combinator_to_selector ([[maybe_unused]] KatanaParser *parser,
                                                       KatanaSelectorRelation rel,
                                                       KatanaSelector *sel) {
    if (nullptr == sel)
        return nullptr;
    KatanaSelector *end = sel;
    while (nullptr != end->tagHistory)
        end = end->tagHistory;
    end->relation = rel;
    return sel;
}

KatanaRule *katana_new_style_rule (KatanaParser *parser, KatanaArray *selectors) {
    KatanaArray *decls = nullptr;
    KatanaArray *nested_rules = nullptr;
    katana_pop_style_body(parser, &decls, &nested_rules);

    assert(nullptr != selectors);
    if (nullptr == selectors)
        return nullptr;

    for (size_t i = 0; i < selectors->length; ++i) {
        KatanaSelector *sel = selectors->data[i];
        if (nullptr != sel) {
            sel->specificity = katana_calc_specificity_for_selector(sel);
        }
    }

    KatanaStyleRule *rule = katana_parser_allocate(parser, sizeof(KatanaStyleRule));
    rule->base.name = "style";
    rule->base.type = KatanaRuleStyle;
    rule->selectors = selectors;
    // Do not check decls, when we encounter something like `selectors {}`, treat it as valid.
    rule->declarations = decls;
    rule->rules = nested_rules;

    return (KatanaRule *) rule;
}

KatanaRule *katana_new_namespace_rule (KatanaParser *parser, const KatanaParserString *prefix,
                                       const KatanaParserString *uri) {
    KatanaNamespaceRule *rule = katana_parser_allocate(parser, sizeof(KatanaNamespaceRule));
    rule->base.name = "namespace";
    rule->base.type = KatanaRuleNamespace;
    rule->prefix = (nullptr != prefix && nullptr != prefix->data && prefix->length > 0)
                       ? katana_string_to_characters(parser, prefix)
                       : nullptr;
    rule->uri = (nullptr != uri && nullptr != uri->data)
                    ? katana_string_to_characters(parser, uri)
                    : nullptr;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_font_face (KatanaParser *parser) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaFontFaceRule *rule = katana_parser_allocate(parser, sizeof(KatanaFontFaceRule));
    rule->base.name = "font-face";
    rule->base.type = KatanaRuleFontFace;
    rule->declarations = decls;

    return (KatanaRule *) rule;
}

KatanaRule *katana_new_keyframes_rule (KatanaParser *parser, KatanaParserString *name, KatanaArray *keyframes,
                                       [[maybe_unused]] bool isPrefixed) {
    KatanaKeyframesRule *rule = katana_parser_allocate(parser, sizeof(KatanaKeyframesRule));
    rule->base.name = "keyframes";
    rule->base.type = KatanaRuleKeyframes;
    rule->name = katana_string_to_characters(parser, name);
    rule->keyframes = keyframes;
    return (KatanaRule *) rule;
}

KatanaKeyframe *katana_new_keyframe (KatanaParser *parser, KatanaArray *selectors) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaKeyframe *keyframe = katana_parser_allocate(parser, sizeof(KatanaKeyframe));
    keyframe->selectors = selectors;
    keyframe->declarations = decls;
    return keyframe;
}

KatanaArray *katana_new_Keyframe_list (KatanaParser *parser) {
    return katana_new_array(parser);
}

void katana_keyframe_rule_list_add (KatanaParser *parser, KatanaKeyframe *keyframe, KatanaArray *list) {
    assert(keyframe);
    katana_array_add(parser, keyframe, list);
}

void katana_set_charset (KatanaParser *parser, KatanaParserString *charset) {
    if (nullptr == parser || nullptr == parser->output || nullptr == parser->output->stylesheet || nullptr == charset)
        return;
    parser->output->stylesheet->encoding = katana_string_to_characters(parser, charset);
}

KatanaRule *katana_new_import_rule (KatanaParser *parser, KatanaParserString *href,
                                    const KatanaParserString *layer, const KatanaParserString *supports,
                                    KatanaArray *media) {
    KatanaImportRule *rule = katana_parser_allocate(parser, sizeof(KatanaImportRule));
    rule->base.name = "import";
    rule->base.type = KatanaRuleImport;
    rule->href = katana_string_to_characters(parser, href);
    rule->layer = (nullptr != layer && nullptr != layer->data)
                      ? katana_string_to_characters(parser, layer)
                      : nullptr;
    rule->supports = (nullptr != supports && nullptr != supports->data)
                         ? katana_string_to_characters(parser, supports)
                         : nullptr;
    rule->medias = media;
    return (KatanaRule *) rule;
}

KatanaValue *katana_new_value (KatanaParser *parser) {
    return katana_parser_allocate(parser, sizeof(KatanaValue));
}

static KatanaValueFunction *katana_new_function (KatanaParser *parser, KatanaParserString *name, KatanaArray *args) {
    KatanaValueFunction *func = katana_parser_allocate(parser, sizeof(KatanaValueFunction));
    func->name = katana_string_to_characters(parser, name);
    func->args = args;
    return func;
}

KatanaValue *katana_new_number_value (KatanaParser *parser, int sign, KatanaParserNumber *value, KatanaValueUnit unit) {
    KatanaValue *v = katana_new_value(parser);
    v->id = KatanaValueInvalid;
    v->isInt = false;
    v->fValue = sign * value->val;
    v->unit = unit;
    if (sign >= 0) {
        v->raw = katana_string_to_characters(parser, &value->raw);
    } else {
        v->raw = katana_string_to_characters_with_prefix_char(parser, &value->raw, '-');
    }
    return v;
}

KatanaValue *katana_new_dimension_value (KatanaParser *parser, KatanaParserNumber *value, KatanaValueUnit unit) {
    KatanaValue *v = katana_new_value(parser);
    v->id = KatanaValueInvalid;
    v->isInt = false;
    v->fValue = value->val;
    v->raw = katana_string_to_characters(parser, &value->raw);
    v->unit = unit;
    return v;
}

KatanaValue *katana_new_operator_value (KatanaParser *parser, int value) {
    KatanaValue *v = katana_new_value(parser);
    v->id = KatanaValueInvalid;
    v->isInt = false;
    v->unit = KATANA_VALUE_PARSER_OPERATOR;
    v->iValue = value;
    return v;
}

KatanaValue *katana_new_ident_value (KatanaParser *parser, KatanaParserString *value) {
    KatanaValue *v = katana_new_value(parser);
    // is it necessary to do this ?
    // v.id = cssValueKeywordID(string);
    v->id = KatanaValueCustom;
    v->isInt = false;
    v->unit = KATANA_VALUE_IDENT;
    v->string = katana_string_to_characters(parser, value);
    return v;
}

KatanaValue *katana_new_function_value (KatanaParser *parser, KatanaParserString *name, KatanaArray *args) {
    KatanaValueFunction *func = katana_new_function(parser, name, args);
    KatanaValue *value = katana_new_value(parser);
    value->unit = KATANA_VALUE_PARSER_FUNCTION;
    value->function = func;
    return value;
}

KatanaValue *katana_new_list_value (KatanaParser *parser, KatanaArray *list) {
    KatanaValue *value = katana_new_value(parser);
    value->unit = KATANA_VALUE_PARSER_LIST;
    value->list = list;
    return value;
}

KatanaValue *katana_new_bracket_list_value (KatanaParser *parser, KatanaArray *list) {
    KatanaValue *value = katana_new_value(parser);
    value->unit = KATANA_VALUE_PARSER_BRACKET_LIST;
    value->list = list;
    return value;
}

KatanaValue *katana_new_brace_block_value (KatanaParser *parser, KatanaArray *list) {
    KatanaValue *value = katana_new_value(parser);
    value->unit = KATANA_VALUE_PARSER_BRACE_BLOCK;
    value->list = list;
    return value;
}

void katana_value_set_string (KatanaParser *parser, KatanaValue *value, KatanaParserString *string) {
    value->string = katana_string_to_characters(parser, string);
}

void katana_value_set_sign (KatanaParser *parser, KatanaValue *value, int sign) {
    if (nullptr == value)
        return;
    value->fValue *= sign;

    if (sign < 0 && nullptr != value->raw) {
        const char *raw = value->raw;
        size_t len = strlen(raw);
        size_t alloc_size;
        if (ckd_add(&alloc_size, len, 2)) {
            abort();
        }
        char *new_str = katana_parser_allocate(parser, alloc_size);
        new_str[0] = '-';
        memcpy(new_str + 1, raw, len + 1);
        value->raw = new_str;
        katana_parser_deallocate(parser, (void *) raw);
    }
}


KatanaArray *katana_new_value_list (KatanaParser *parser) {
    return katana_new_array(parser);
}

void katana_value_list_insert (KatanaParser *parser, KatanaValue *value, size_t index, KatanaArray *list) {
    assert(nullptr != value);
    if (value == nullptr)
        return;
    katana_array_insert_at(parser, value, index, list);
}

void katana_value_list_add (KatanaParser *parser, KatanaValue *value, KatanaArray *list) {
    assert(nullptr != value);
    if (value == nullptr)
        return;
    katana_array_add(parser, value, list);
}

void katana_value_list_steal_values (KatanaParser *parser, KatanaArray *values, KatanaArray *list) {
    assert(nullptr != values && values->length);
    if (values == nullptr || 0 == values->length)
        return;
    for (size_t i = 0; i < values->length; ++i)
        katana_value_list_add(parser, values->data[i], list);
    katana_parser_deallocate(parser, (void *) values);
}


static bool katana_is_ascii_important (const char *s) {
    return nullptr != s && katana_ascii_strcasecmp(s, "important") == 0;
}

bool katana_new_declaration (KatanaParser *parser, KatanaParserString *name, bool important, KatanaArray *values) {
    if (!important && values && values->length >= 2) {
        KatanaValue *bang = values->data[values->length - 2];
        KatanaValue *ident = values->data[values->length - 1];
        if (bang && bang->unit == KATANA_VALUE_PARSER_OPERATOR && bang->iValue == '!' &&
            ident && ident->unit == KATANA_VALUE_IDENT && katana_is_ascii_important(ident->string)) {
            values->length -= 2;
            important = true;
        }
    }
    KatanaDeclaration *decl = katana_parser_allocate(parser, sizeof(KatanaDeclaration));
    decl->property = katana_string_to_characters(parser, name);
    decl->important = important;
    decl->values = values;
    decl->raw = katana_stringify_value_list(parser, values);
    katana_array_add(parser, decl, parser->parsed_declarations);

    return true;
}

void katana_parser_reset_declarations (KatanaParser *parser) {
    parser->parsed_declarations = katana_new_array(parser);
}

KatanaRule *katana_new_media_rule (KatanaParser *parser, KatanaArray *medias, KatanaArray *rules) {
    if (medias == nullptr)
        return nullptr;

    KatanaMediaRule *rule = katana_parser_allocate(parser, sizeof(KatanaMediaRule));
    rule->base.name = "media";
    rule->base.type = KatanaRuleMedia;
    rule->medias = medias;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    return (KatanaRule *) rule;
}

KatanaParserString katana_concat_strings3 (KatanaParser *parser, const KatanaParserString *a,
                                           const char *mid, const KatanaParserString *b) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != a)
        katana_string_append_len(parser, a->data, a->length, &buf);
    if (nullptr != mid)
        katana_string_append_characters(parser, mid, &buf);
    if (nullptr != b)
        katana_string_append_len(parser, b->data, b->length, &buf);
    return buf;
}

KatanaParserString katana_wrap_string (KatanaParser *parser, const char *prefix,
                                       const KatanaParserString *mid, const char *suffix) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != prefix)
        katana_string_append_characters(parser, prefix, &buf);
    if (nullptr != mid)
        katana_string_append_len(parser, mid->data, mid->length, &buf);
    if (nullptr != suffix)
        katana_string_append_characters(parser, suffix, &buf);
    return buf;
}

KatanaParserString katana_supports_decl_to_string (KatanaParser *parser, const KatanaParserString *prop,
                                                   KatanaArray *values, bool important) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    katana_string_append_char(parser, '(', &buf);
    if (nullptr != prop)
        katana_string_append_len(parser, prop->data, prop->length, &buf);
    katana_string_append_characters(parser, ": ", &buf);
    const char *vstr = katana_stringify_value_list(parser, values);
    if (nullptr != vstr) {
        katana_string_append_characters(parser, vstr, &buf);
        katana_parser_deallocate(parser, (void *) vstr);
    }
    if (important)
        katana_string_append_characters(parser, " !important", &buf);
    katana_string_append_char(parser, ')', &buf);
    return buf;
}

KatanaParserString katana_supports_selector_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                       KatanaArray *selectors) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != fn)
        katana_string_append_len(parser, fn->data, fn->length, &buf);
    else
        katana_string_append_characters(parser, "selector(", &buf);
    if (nullptr != selectors) {
        for (size_t i = 0; i < selectors->length; ++i) {
            KatanaParserString *s = katana_selector_to_string(parser, selectors->data[i], nullptr);
            if (nullptr != s) {
                katana_string_append_len(parser, s->data, s->length, &buf);
                katana_parser_deallocate(parser, (void *) s->data);
                katana_parser_deallocate(parser, (void *) s);
            }
            if (i + 1 < selectors->length)
                katana_string_append_characters(parser, ", ", &buf);
        }
    }
    katana_string_append_char(parser, ')', &buf);
    return buf;
}

KatanaParserString katana_supports_func_arg_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                       const KatanaParserString *arg, bool is_string) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != fn)
        katana_string_append_len(parser, fn->data, fn->length, &buf);
    if (nullptr != arg) {
        if (is_string) {
            const char *s = katana_string_to_characters(parser, arg);
            if (nullptr != s) {
                katana_string_append_css_string(parser, s, &buf);
                katana_parser_deallocate(parser, (void *) s);
            }
        } else {
            katana_string_append_len(parser, arg->data, arg->length, &buf);
        }
    }
    katana_string_append_char(parser, ')', &buf);
    return buf;
}

KatanaParserString katana_container_style_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                     const KatanaParserString *inner) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != fn)
        katana_string_append_len(parser, fn->data, fn->length, &buf);
    else
        katana_string_append_characters(parser, "style(", &buf);
    if (nullptr != inner)
        katana_string_append_len(parser, inner->data, inner->length, &buf);
    katana_string_append_char(parser, ')', &buf);
    return buf;
}

KatanaParserString katana_container_style_prop_to_string (KatanaParser *parser, const KatanaParserString *prop,
                                                          KatanaArray *values, bool important) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != prop)
        katana_string_append_len(parser, prop->data, prop->length, &buf);
    if (nullptr != values) {
        katana_string_append_characters(parser, ": ", &buf);
        const char *vstr = katana_stringify_value_list(parser, values);
        if (nullptr != vstr) {
            katana_string_append_characters(parser, vstr, &buf);
            katana_parser_deallocate(parser, (void *) vstr);
        }
        if (important)
            katana_string_append_characters(parser, " !important", &buf);
    }
    return buf;
}

KatanaParserString katana_format_pseudo_arg (KatanaParser *parser, const KatanaParserString *str, bool is_string) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != str) {
        if (is_string) {
            const char *s = katana_string_to_characters(parser, str);
            if (nullptr != s) {
                katana_string_append_css_string(parser, s, &buf);
                katana_parser_deallocate(parser, (void *) s);
            }
        } else {
            katana_string_append_len(parser, str->data, str->length, &buf);
        }
    }
    return buf;
}

KatanaParserString katana_format_page_pseudo (KatanaParser *parser, const KatanaParserString *ident) {
    return katana_wrap_string(parser, ":", ident, "");
}

KatanaParserString katana_general_func_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                  KatanaArray *values) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != fn)
        katana_string_append_len(parser, fn->data, fn->length, &buf);
    if (nullptr != values && values->length > 0) {
        const char *vstr = katana_stringify_value_list(parser, values);
        if (nullptr != vstr) {
            katana_string_append_characters(parser, vstr, &buf);
            katana_parser_deallocate(parser, (void *) vstr);
        }
    }
    katana_string_append_char(parser, ')', &buf);
    return buf;
}

KatanaValue *katana_new_keyframe_timeline_value (KatanaParser *parser, const KatanaParserString *name,
                                                 int sign, const KatanaParserNumber *pct) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != name && nullptr != name->data && name->length > 0) {
        katana_string_append_len(parser, name->data, name->length, &buf);
        katana_string_append_char(parser, ' ', &buf);
    }
    if (sign < 0)
        katana_string_append_char(parser, '-', &buf);
    if (nullptr != pct && nullptr != pct->raw.data && pct->raw.length > 0)
        katana_string_append_len(parser, pct->raw.data, pct->raw.length, &buf);

    KatanaValue *val = katana_new_value(parser);
    val->id = KatanaValueInvalid;
    val->isInt = false;
    val->unit = KATANA_VALUE_IDENT;
    val->string = katana_string_to_characters(parser, &buf);
    val->raw = val->string;
    katana_parser_deallocate(parser, (void *) buf.data);
    return val;
}

KatanaRule *katana_new_supports_rule (KatanaParser *parser, KatanaParserString *condition, KatanaArray *rules) {
    KatanaSupportsRule *rule = katana_parser_allocate(parser, sizeof(KatanaSupportsRule));
    rule->base.name = "supports";
    rule->base.type = KatanaRuleSupports;
    rule->condition = condition != nullptr ? katana_string_to_characters(parser, condition) : nullptr;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = nullptr;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_layer_rule (KatanaParser *parser, KatanaArray *names, KatanaArray *rules) {
    KatanaLayerRule *rule = katana_parser_allocate(parser, sizeof(KatanaLayerRule));
    rule->base.name = "layer";
    rule->base.type = KatanaRuleLayer;
    rule->names = names != nullptr ? names : katana_new_array(parser);
    rule->rules = rules;
    rule->declarations = nullptr;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_container_rule (KatanaParser *parser, const KatanaParserString *name,
                                       const KatanaParserString *condition, KatanaArray *rules) {
    KatanaContainerRule *rule = katana_parser_allocate(parser, sizeof(KatanaContainerRule));
    rule->base.name = "container";
    rule->base.type = KatanaRuleContainer;
    rule->name = (nullptr != name && nullptr != name->data && name->length > 0)
                     ? katana_string_to_characters(parser, name)
                     : nullptr;
    rule->condition = condition != nullptr ? katana_string_to_characters(parser, condition) : nullptr;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = nullptr;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_scope_rule (KatanaParser *parser, KatanaArray *root, KatanaArray *limit, KatanaArray *rules) {
    KatanaScopeRule *rule = katana_parser_allocate(parser, sizeof(KatanaScopeRule));
    rule->base.name = "scope";
    rule->base.type = KatanaRuleScope;
    rule->root = root;
    rule->limit = limit;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = nullptr;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_property_rule (KatanaParser *parser, const KatanaParserString *name) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaPropertyRule *rule = katana_parser_allocate(parser, sizeof(KatanaPropertyRule));
    rule->base.name = "property";
    rule->base.type = KatanaRuleProperty;
    rule->name = name != nullptr ? katana_string_to_characters(parser, name) : nullptr;
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_starting_style_rule (KatanaParser *parser, KatanaArray *rules) {
    KatanaStartingStyleRule *rule = katana_parser_allocate(parser, sizeof(KatanaStartingStyleRule));
    rule->base.name = "starting-style";
    rule->base.type = KatanaRuleStartingStyle;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = nullptr;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_page_margin_rule (KatanaParser *parser, const KatanaParserString *at_name) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaPageMarginRule *rule = katana_parser_allocate(parser, sizeof(KatanaPageMarginRule));
    rule->base.name = at_name != nullptr ? katana_string_to_characters(parser, at_name) : nullptr;
    rule->base.type = KatanaRulePageMargin;
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_page_rule (KatanaParser *parser, const KatanaParserString *selector) {
    KatanaArray *decls = nullptr;
    KatanaArray *margin_rules = nullptr;
    katana_pop_style_body(parser, &decls, &margin_rules);

    KatanaPageRule *rule = katana_parser_allocate(parser, sizeof(KatanaPageRule));
    rule->base.name = "page";
    rule->base.type = KatanaRulePage;
    rule->selector = (nullptr != selector && nullptr != selector->data && selector->length > 0)
                         ? katana_string_to_characters(parser, selector)
                         : nullptr;
    rule->declarations = decls;
    rule->margin_rules = margin_rules;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_counter_style_rule (KatanaParser *parser, const KatanaParserString *name) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaCounterStyleRule *rule = katana_parser_allocate(parser, sizeof(KatanaCounterStyleRule));
    rule->base.name = "counter-style";
    rule->base.type = KatanaRuleCounterStyle;
    rule->name = name != nullptr ? katana_string_to_characters(parser, name) : nullptr;
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_position_try_rule (KatanaParser *parser, const KatanaParserString *name) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaPositionTryRule *rule = katana_parser_allocate(parser, sizeof(KatanaPositionTryRule));
    rule->base.name = "position-try";
    rule->base.type = KatanaRulePositionTry;
    rule->name = name != nullptr ? katana_string_to_characters(parser, name) : nullptr;
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_view_transition_rule (KatanaParser *parser) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaViewTransitionRule *rule = katana_parser_allocate(parser, sizeof(KatanaViewTransitionRule));
    rule->base.name = "view-transition";
    rule->base.type = KatanaRuleViewTransition;
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_font_palette_values_rule (KatanaParser *parser, const KatanaParserString *name) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaFontPaletteValuesRule *rule = katana_parser_allocate(parser, sizeof(KatanaFontPaletteValuesRule));
    rule->base.name = "font-palette-values";
    rule->base.type = KatanaRuleFontPaletteValues;
    rule->name = name != nullptr ? katana_string_to_characters(parser, name) : nullptr;
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_font_feature_block_rule (KatanaParser *parser, const KatanaParserString *at_name) {
    KatanaArray *decls = nullptr;
    katana_pop_style_body(parser, &decls, nullptr);

    KatanaFontFeatureBlockRule *rule = katana_parser_allocate(parser, sizeof(KatanaFontFeatureBlockRule));
    rule->base.name = at_name != nullptr ? katana_string_to_characters(parser, at_name) : nullptr;
    rule->base.type = KatanaRuleFontFeatureBlock;
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_font_feature_values_rule (KatanaParser *parser, KatanaArray *families, KatanaArray *rules) {
    KatanaFontFeatureValuesRule *rule = katana_parser_allocate(parser, sizeof(KatanaFontFeatureValuesRule));
    rule->base.name = "font-feature-values";
    rule->base.type = KatanaRuleFontFeatureValues;
    rule->families = families != nullptr ? families : katana_new_array(parser);
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_nested_media_rule (KatanaParser *parser, KatanaArray *medias) {
    KatanaArray *decls = nullptr;
    KatanaArray *rules = nullptr;
    katana_pop_style_body(parser, &decls, &rules);
    if (nullptr == medias)
        return nullptr;

    KatanaMediaRule *rule = katana_parser_allocate(parser, sizeof(KatanaMediaRule));
    rule->base.name = "media";
    rule->base.type = KatanaRuleMedia;
    rule->medias = medias;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_nested_supports_rule (KatanaParser *parser, KatanaParserString *condition) {
    KatanaArray *decls = nullptr;
    KatanaArray *rules = nullptr;
    katana_pop_style_body(parser, &decls, &rules);

    KatanaSupportsRule *rule = katana_parser_allocate(parser, sizeof(KatanaSupportsRule));
    rule->base.name = "supports";
    rule->base.type = KatanaRuleSupports;
    rule->condition = condition != nullptr ? katana_string_to_characters(parser, condition) : nullptr;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_nested_layer_rule (KatanaParser *parser, KatanaArray *names) {
    KatanaArray *decls = nullptr;
    KatanaArray *rules = nullptr;
    katana_pop_style_body(parser, &decls, &rules);

    KatanaLayerRule *rule = katana_parser_allocate(parser, sizeof(KatanaLayerRule));
    rule->base.name = "layer";
    rule->base.type = KatanaRuleLayer;
    rule->names = names != nullptr ? names : katana_new_array(parser);
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_nested_container_rule (KatanaParser *parser, const KatanaParserString *name,
                                              const KatanaParserString *condition) {
    KatanaArray *decls = nullptr;
    KatanaArray *rules = nullptr;
    katana_pop_style_body(parser, &decls, &rules);

    KatanaContainerRule *rule = katana_parser_allocate(parser, sizeof(KatanaContainerRule));
    rule->base.name = "container";
    rule->base.type = KatanaRuleContainer;
    rule->name = (nullptr != name && nullptr != name->data && name->length > 0)
                     ? katana_string_to_characters(parser, name)
                     : nullptr;
    rule->condition = condition != nullptr ? katana_string_to_characters(parser, condition) : nullptr;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_nested_scope_rule (KatanaParser *parser, KatanaArray *root, KatanaArray *limit) {
    KatanaArray *decls = nullptr;
    KatanaArray *rules = nullptr;
    katana_pop_style_body(parser, &decls, &rules);

    KatanaScopeRule *rule = katana_parser_allocate(parser, sizeof(KatanaScopeRule));
    rule->base.name = "scope";
    rule->base.type = KatanaRuleScope;
    rule->root = root;
    rule->limit = limit;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaRule *katana_new_nested_starting_style_rule (KatanaParser *parser) {
    KatanaArray *decls = nullptr;
    KatanaArray *rules = nullptr;
    katana_pop_style_body(parser, &decls, &rules);

    KatanaStartingStyleRule *rule = katana_parser_allocate(parser, sizeof(KatanaStartingStyleRule));
    rule->base.name = "starting-style";
    rule->base.type = KatanaRuleStartingStyle;
    rule->rules = rules != nullptr ? rules : katana_new_rule_list(parser);
    rule->declarations = decls;
    return (KatanaRule *) rule;
}

KatanaMediaQueryExp *
katana_new_media_query_range_exp (KatanaParser *parser, KatanaParserString *feature,
                                  KatanaArray *values, const KatanaParserString *raw) {
    assert(nullptr != feature);
    if (nullptr == feature)
        return nullptr;

    KatanaMediaQueryExp *exp = katana_parser_allocate(parser, sizeof(KatanaMediaQueryExp));
    exp->feature = katana_string_to_characters(parser, feature);
    exp->values = values;
    exp->raw = raw != nullptr
                   ? katana_string_to_characters(parser, raw)
                   : katana_stringify_value_list(parser, values);
    exp->is_range = true;
    exp->is_or = false;
    return exp;
}

static void katana_format_media_exp_into (KatanaParser *parser, KatanaMediaQueryExp *exp,
                                          KatanaParserString *buf) {
    if (nullptr == exp)
        return;
    katana_string_append_char(parser, '(', buf);
    if (exp->is_range && nullptr != exp->raw) {
        katana_string_append_characters(parser, exp->raw, buf);
    } else {
        if (nullptr != exp->feature)
            katana_string_append_characters(parser, exp->feature, buf);
        if (nullptr != exp->values && exp->values->length > 0) {
            const char *vstr = katana_stringify_value_list(parser, exp->values);
            if (nullptr != vstr) {
                katana_string_append_characters(parser, ": ", buf);
                katana_string_append_characters(parser, vstr, buf);
                katana_parser_deallocate(parser, (void *) vstr);
            }
        }
    }
    katana_string_append_char(parser, ')', buf);
}

KatanaMediaQueryExp *
katana_new_media_query_paren_exp (KatanaParser *parser, KatanaArray *exps, bool negate) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (negate)
        katana_string_append_characters(parser, "not ", &buf);
    if (nullptr != exps) {
        for (size_t i = 0; i < exps->length; ++i) {
            KatanaMediaQueryExp *sub = exps->data[i];
            if (i > 0)
                katana_string_append_characters(parser, (sub && sub->is_or) ? " or " : " and ", &buf);
            katana_format_media_exp_into(parser, sub, &buf);
        }
    }
    KatanaMediaQueryExp *exp = katana_parser_allocate(parser, sizeof(KatanaMediaQueryExp));
    exp->feature = nullptr;
    exp->values = nullptr;
    exp->raw = katana_string_to_characters(parser, &buf);
    katana_parser_deallocate(parser, (void *) buf.data);
    exp->is_range = true;
    exp->is_or = false;
    return exp;
}

KatanaParserString katana_media_query_exp_to_string (KatanaParser *parser, KatanaMediaQueryExp *exp) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    katana_format_media_exp_into(parser, exp, &buf);
    return buf;
}

KatanaParserString katana_media_range_left_to_string (KatanaParser *parser, KatanaArray *left,
                                                      const KatanaParserString *op,
                                                      const KatanaParserString *feature) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    const char *lstr = katana_stringify_value_list(parser, left);
    if (nullptr != lstr) {
        katana_string_append_characters(parser, lstr, &buf);
        katana_parser_deallocate(parser, (void *) lstr);
    }
    katana_string_append_char(parser, ' ', &buf);
    if (nullptr != op)
        katana_string_append_len(parser, op->data, op->length, &buf);
    katana_string_append_char(parser, ' ', &buf);
    if (nullptr != feature)
        katana_string_append_len(parser, feature->data, feature->length, &buf);
    return buf;
}

KatanaParserString katana_media_range_right_to_string (KatanaParser *parser, const KatanaParserString *feature,
                                                       const KatanaParserString *op, KatanaArray *right) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    if (nullptr != feature)
        katana_string_append_len(parser, feature->data, feature->length, &buf);
    katana_string_append_char(parser, ' ', &buf);
    if (nullptr != op)
        katana_string_append_len(parser, op->data, op->length, &buf);
    katana_string_append_char(parser, ' ', &buf);
    const char *rstr = katana_stringify_value_list(parser, right);
    if (nullptr != rstr) {
        katana_string_append_characters(parser, rstr, &buf);
        katana_parser_deallocate(parser, (void *) rstr);
    }
    return buf;
}

KatanaParserString katana_media_range_between_to_string (KatanaParser *parser, KatanaArray *left,
                                                         const KatanaParserString *op1,
                                                         const KatanaParserString *feature,
                                                         const KatanaParserString *op2,
                                                         KatanaArray *right) {
    KatanaParserString buf;
    katana_string_init(parser, &buf);
    const char *lstr = katana_stringify_value_list(parser, left);
    if (nullptr != lstr) {
        katana_string_append_characters(parser, lstr, &buf);
        katana_parser_deallocate(parser, (void *) lstr);
    }
    katana_string_append_char(parser, ' ', &buf);
    if (nullptr != op1)
        katana_string_append_len(parser, op1->data, op1->length, &buf);
    katana_string_append_char(parser, ' ', &buf);
    if (nullptr != feature)
        katana_string_append_len(parser, feature->data, feature->length, &buf);
    katana_string_append_char(parser, ' ', &buf);
    if (nullptr != op2)
        katana_string_append_len(parser, op2->data, op2->length, &buf);
    katana_string_append_char(parser, ' ', &buf);
    const char *rstr = katana_stringify_value_list(parser, right);
    if (nullptr != rstr) {
        katana_string_append_characters(parser, rstr, &buf);
        katana_parser_deallocate(parser, (void *) rstr);
    }
    return buf;
}

KatanaArray *katana_new_media_list (KatanaParser *parser) {
    return katana_new_array(parser);
}

void katana_media_list_add (KatanaParser *parser, KatanaMediaQuery *media_query, KatanaArray *medias) {
    if (nullptr != media_query) {
        katana_array_add(parser, media_query, medias);
    }
}

KatanaMediaQuery *katana_new_media_query (KatanaParser *parser, KatanaMediaQueryRestrictor r, KatanaParserString *type,
                                          KatanaArray *exps) {
    KatanaMediaQuery *media_query = katana_parser_allocate(parser, sizeof(KatanaMediaQuery));
    media_query->restrictor = r;
    media_query->type = type == nullptr ? nullptr : katana_string_to_characters(parser, type);
    media_query->expressions = exps;
    return media_query;
}

KatanaMediaQueryExp *
katana_new_media_query_exp (KatanaParser *parser, KatanaParserString *feature, KatanaArray *values) {
    assert(nullptr != feature);
    if (nullptr == feature)
        return nullptr;

    KatanaMediaQueryExp *exp = katana_parser_allocate(parser, sizeof(KatanaMediaQueryExp));
    exp->feature = katana_string_to_characters(parser, feature);
    exp->values = values;
    exp->raw = katana_stringify_value_list(parser, values);
    return exp;
}


void katana_media_query_exp_list_add (KatanaParser *parser, KatanaMediaQueryExp *exp, KatanaArray *list) {
    assert(nullptr != exp);
    if (nullptr == exp)
        return;
    katana_array_add(parser, exp, list);
}

KatanaArray *katana_new_media_query_exp_list (KatanaParser *parser) {
    return katana_new_array(parser);
}


KatanaArray *katana_new_rule_list (KatanaParser *parser) {
    return katana_new_array(parser);
}

KatanaArray *katana_rule_list_add (KatanaParser *parser, KatanaRule *rule, KatanaArray *rule_list) {
    if (nullptr != rule) {
        if (nullptr == rule_list)
            rule_list = katana_new_rule_list(parser);
        katana_array_add(parser, rule, rule_list);
    }

    return rule_list;
}


KatanaQualifiedName *katana_new_qualified_name (KatanaParser *parser, const KatanaParserString *prefix,
                                                const KatanaParserString *local, const KatanaParserString *uri) {
    KatanaQualifiedName *name = katana_parser_allocate(parser, sizeof(KatanaQualifiedName));
    name->prefix = prefix == nullptr ? nullptr : katana_string_to_characters(parser, prefix);
    name->local = local == nullptr ? nullptr : katana_string_to_characters(parser, local);
    name->uri = uri == nullptr ? nullptr : katana_string_to_characters(parser, uri);
    return name;
}

static KatanaSelectorRareData *katana_new_rare_data (KatanaParser *parser) {
    KatanaSelectorRareData *data = katana_parser_allocate(parser, sizeof(KatanaSelectorRareData));
    data->value = nullptr;
    data->attribute = nullptr;
    data->argument = nullptr;
    data->selectors = nullptr;
    return data;
}

KatanaSelector *katana_new_selector (KatanaParser *parser) {
    KatanaSelector *selector = katana_parser_allocate(parser, sizeof(KatanaSelector));
    selector->data = katana_new_rare_data(parser);
    selector->tag = nullptr;
    selector->match = 0;
    selector->pseudo = KatanaPseudoNotParsed;
    selector->relation = 0;
    selector->specificity = 0;
    selector->tagHistory = nullptr;
#if KATANA_PARSER_DEBUG
    katana_array_add(parser, selector, parser->parsed_selectors);
#endif // #if KATANA_PARSER_DEBUG
    return selector;
}

KatanaSelector *katana_sink_floating_selector ([[maybe_unused]] KatanaParser *parser, KatanaSelector *selector) {
#if KATANA_PARSER_DEBUG
    katana_array_remove(parser, selector, parser->parsed_selectors);
#endif // #if KATANA_PARSER_DEBUG
    return selector;
}

KatanaSelector *katana_rewrite_specifier_with_element_name (KatanaParser *parser, KatanaParserString *tag,
                                                            KatanaSelector *specifier) {
    KatanaSelector *prepend = katana_new_selector(parser);
    prepend->tag = katana_new_qualified_name(parser, nullptr, tag, &parser->default_namespace);
    prepend->match = KatanaSelectorMatchTag;
    prepend->tagHistory = katana_sink_floating_selector(parser, specifier);
    prepend->relation = KatanaSelectorRelationSubSelector;
    return prepend;
}

KatanaSelector *katana_rewrite_specifier_with_namespace_if_needed ([[maybe_unused]] KatanaParser *parser,
                                                                   KatanaSelector *specifiers) {
    return specifiers;
}

KatanaSelector *katana_rewrite_specifiers (KatanaParser *parser, KatanaSelector *specifiers,
                                           KatanaSelector *newSpecifier) {
    if (katana_selector_crosses_tree_scopes(newSpecifier)) {
        // Unknown pseudo element always goes at the top of selector chain.
        katana_selector_append(parser, newSpecifier, katana_sink_floating_selector(parser, specifiers),
                               KatanaSelectorRelationShadowPseudo);
        return newSpecifier;
    }
    if (katana_selector_is_content_pseudo_element(newSpecifier)) {
        katana_selector_append(parser, newSpecifier, katana_sink_floating_selector(parser, specifiers),
                               KatanaSelectorRelationSubSelector);
        return newSpecifier;
    }
    if (katana_selector_crosses_tree_scopes(specifiers)) {
        // Specifiers for unknown pseudo element go right behind it in the chain.
        katana_selector_insert(parser, specifiers, katana_sink_floating_selector(parser, newSpecifier),
                               KatanaSelectorRelationSubSelector, KatanaSelectorRelationShadowPseudo);
        return specifiers;
    }
    if (katana_selector_is_content_pseudo_element(specifiers)) {
        katana_selector_insert(parser, specifiers, katana_sink_floating_selector(parser, newSpecifier),
                               KatanaSelectorRelationSubSelector, KatanaSelectorRelationSubSelector);
        return specifiers;
    }

    katana_selector_append(parser, specifiers, katana_sink_floating_selector(parser, newSpecifier),
                           KatanaSelectorRelationSubSelector);
    return specifiers;
}

void katana_adopt_selector_list (KatanaParser *parser, KatanaArray *selectors, KatanaSelector *selector) {
    katana_parser_log(parser, "katana_adopt_selector_list");
    selector->data->selectors = selectors;
}

void katana_selector_append (KatanaParser *parser, KatanaSelector *selector, KatanaSelector *new_selector,
                             KatanaSelectorRelation relation) {
    katana_parser_log(parser, "katana_selector_append");
    KatanaSelector *end = selector;
    while (nullptr != end->tagHistory)
        end = end->tagHistory;
    end->relation = relation;
    end->tagHistory = new_selector;
}

void katana_selector_insert (KatanaParser *parser, KatanaSelector *selector, KatanaSelector *new_selector,
                             KatanaSelectorRelation before, KatanaSelectorRelation after) {
    katana_parser_log(parser, "katana_selector_insert");

    if (nullptr != selector->tagHistory)
        new_selector->tagHistory = selector->tagHistory;
    selector->relation = before;
    new_selector->relation = after;
    selector->tagHistory = new_selector;
}

KatanaArray *katana_new_selector_list (KatanaParser *parser) {
    return katana_new_array(parser);
}

void katana_selector_list_add (KatanaParser *parser, KatanaSelector *selector, KatanaArray *list) {
    assert(nullptr != selector);
    if (nullptr == selector)
        return;

    katana_array_add(parser, selector, list);
}

void katana_selector_set_value (KatanaParser *parser, KatanaSelector *selector, KatanaParserString *value) {
    selector->data->value = katana_string_to_characters(parser, value);
}

void katana_selector_set_argument_with_number (KatanaParser *parser, KatanaSelector *selector, int sign,
                                               KatanaParserNumber *value) {
    if (sign >= 0) {
        selector->data->argument = katana_string_to_characters(parser, &value->raw);
    } else {
        selector->data->argument = katana_string_to_characters_with_prefix_char(parser, &value->raw, '-');
    }
}

void katana_selector_set_argument (KatanaParser *parser, KatanaSelector *selector, KatanaParserString *argument) {
    selector->data->argument = katana_string_to_characters(parser, argument);
}

bool katana_parse_attribute_match_type ([[maybe_unused]] KatanaParser *parser,
                                        KatanaAttributeMatchType *type,
                                        const KatanaParserString *attr) {
    if (nullptr == type || nullptr == attr || nullptr == attr->data || attr->length != 1)
        return false;
    char flag = attr->data[0];
    if (flag == 'i' || flag == 'I') {
        *type = KatanaAttributeMatchTypeCaseInsensitive;
        return true;
    }
    if (flag == 's' || flag == 'S') {
        *type = KatanaAttributeMatchTypeCaseSensitiveExplicit;
        return true;
    }
    return false;
}

bool katana_selector_is_simple ([[maybe_unused]] KatanaParser *parser, KatanaSelector *selector) {
    if (nullptr != selector->data->selectors)
        return false;

    if (nullptr == selector->tagHistory)
        return true;
    return false;
}


void katana_add_rule (KatanaParser *parser, KatanaRule *rule) {
    assert(nullptr != rule);
    if (nullptr == rule || nullptr == parser->output || nullptr == parser->output->stylesheet)
        return;

    bool enforce_order = (parser->output->mode == KatanaParserModeStylesheet);
    switch (rule->type) {
        case KatanaRuleImport:
            if (enforce_order && parser->has_non_import_rule)
                return;
            katana_array_add(parser, rule, &parser->output->stylesheet->imports);
            break;
        case KatanaRuleNamespace:
            if (enforce_order && parser->has_non_namespace_rule)
                return;
            if (enforce_order)
                parser->has_non_import_rule = true;
            katana_array_add(parser, rule, &parser->output->stylesheet->namespaces);
            break;
        case KatanaRuleLayer: {
            KatanaLayerRule *lr = (KatanaLayerRule *) rule;
            bool is_statement = (nullptr == lr->rules && nullptr == lr->declarations);
            if (enforce_order && !is_statement) {
                parser->has_non_import_rule = true;
                parser->has_non_namespace_rule = true;
            }
            katana_array_add(parser, rule, &parser->output->stylesheet->rules);
            break;
        }
        default:
            if (enforce_order) {
                parser->has_non_import_rule = true;
                parser->has_non_namespace_rule = true;
            }
            katana_array_add(parser, rule, &parser->output->stylesheet->rules);
            break;
    }
}


bool katana_string_is_function (KatanaParserString *string) {
    return string && (string->length > 0) && (string->data[string->length - 1] == '(');
}


void katanaerror (YYLTYPE *yyloc, void *scanner, struct KatanaInternalParser *parser, char *error) {
    yyscan_t scan = scanner ? scanner : (parser && parser->scanner ? *parser->scanner : nullptr);
    const char *token = scan ? katanaget_text(scan) : "";
    const char *msg = error ? error : "";
    int first_line = yyloc ? yyloc->first_line : 0;
    int first_column = yyloc ? yyloc->first_column : 0;
    int last_line = yyloc ? yyloc->last_line : 0;
    int last_column = yyloc ? yyloc->last_column : 0;
    if (first_line > 0 && first_column < 1)
        first_column = 1;
    if (last_line > 0 && last_column < 1)
        last_column = 1;

#ifdef KATANA_PARSER_DEBUG
#if KATANA_PARSER_DEBUG
    katana_print("[Error] %d.%d - %d.%d: %s at %s\n",
                 first_line,
                 first_column,
                 last_line,
                 last_column,
                 msg,
                 token);

    YYSTYPE *s = scan ? katanaget_lval(scan) : nullptr;
    (void) s;
#endif // #if KATANA_PARSER_DEBUG
#endif // #ifdef KATANA_PARSER_DEBUG

    if (nullptr == parser || nullptr == parser->output)
        return;

    KatanaError *e = (KatanaError *) katana_parser_allocate(parser, sizeof(KatanaError));
    e->type = KatanaParseError;
    e->first_line = first_line;
    e->first_column = first_column;
    e->last_line = last_line;
    e->last_column = last_column;
    snprintf(e->message, KATANA_ERROR_MESSAGE_SIZE, "%s at %s", msg, token);
    katana_array_add(parser, e, &(parser->output->errors));
}

void katana_record_comment (KatanaParser *parser, const char *text, size_t len, KATANALTYPE *loc) {
    if (nullptr == parser || nullptr == parser->output || nullptr == text)
        return;

    const char *inner = text;
    size_t inner_len = len;
    if (inner_len >= 4 && inner[0] == '/' && inner[1] == '*' &&
        inner[inner_len - 2] == '*' && inner[inner_len - 1] == '/') {
        inner += 2;
        inner_len -= 4;
    } else if (inner_len >= 2 && inner[0] == '/' && inner[1] == '*') {
        inner += 2;
        inner_len -= 2;
    }

    KatanaParserString s = {(char *) inner, inner_len, inner_len};
    KatanaComment *c = katana_parser_allocate(parser, sizeof(KatanaComment));
    c->text = katana_string_to_characters(parser, &s);
    c->first_line = loc ? loc->first_line : 0;
    c->first_column = loc ? loc->first_column : 0;
    c->last_line = loc ? loc->last_line : 0;
    c->last_column = loc ? loc->last_column : 0;
    if (c->first_line > 0 && c->first_column < 1)
        c->first_column = 1;
    if (c->last_line > 0 && c->last_column < 1)
        c->last_column = 1;
    katana_array_add(parser, c, &(parser->output->comments));
}

void katana_parser_log ([[maybe_unused]] KatanaParser *parser, [[maybe_unused]] const char *format, ...) {
#ifdef KATANA_PARSER_LOG_ENABLE
#if KATANA_PARSER_LOG_ENABLE
    va_list args;
    va_start(args, format);
    printf(" -> ");
    vprintf(format, args);
    printf("\n");
    va_end(args);
    fflush(stdout);
#endif // #if KATANA_PARSER_LOG_ENABLE
#endif // #ifdef KATANA_PARSER_LOG_ENABLE
}

void katana_parser_report_error ([[maybe_unused]] KatanaParser *parser,
                                 [[maybe_unused]] KatanaSourcePosition *pos,
                                 [[maybe_unused]] const char *format, ...) {
#ifdef KATANA_PARSER_DEBUG
#if KATANA_PARSER_DEBUG
    int end_line = (nullptr != parser && nullptr != parser->scanner) ? katanaget_lineno(*parser->scanner) : 0;
    int end_col = (nullptr != parser && nullptr != parser->scanner) ? katanaget_column(*parser->scanner) : 0;
    printf("[ERROR] %u.%u - %d.%d : ",
           nullptr != pos ? pos->line : 0u,
           nullptr != pos ? pos->column : 0u,
           end_line,
           end_col);
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
    fflush(stdout);
#endif // #if KATANA_PARSER_DEBUG
#endif // #ifdef KATANA_PARSER_DEBUG
}


KatanaSourcePosition *katana_parser_current_location (KatanaParser *parser, [[maybe_unused]] YYLTYPE *yylloc) {
    int line = parser->scanner ? katanaget_lineno(*parser->scanner) : parser->cursor_line;
    int col = parser->scanner ? katanaget_column(*parser->scanner) : parser->cursor_column;
    parser->position->line = line > 0 ? (unsigned int) line : 0u;
    parser->position->column = col > 0 ? (unsigned int) col : 0u;
    return parser->position;
}


static thread_local FILE *g_dump_stream = nullptr;

void katana_print (const char *format, ...) {
    FILE *out = g_dump_stream ? g_dump_stream : stdout;
    va_list args;
    va_start(args, format);
    vfprintf(out, format, args);
    va_end(args);
    fflush(out);
}

void katana_print_stylesheet (KatanaParser *parser, KatanaStylesheet *sheet) {
    if (nullptr == sheet)
        return;

    katana_print("stylesheet with %zu rules.\n", sheet->rules.length);
    for (size_t i = 0; i < sheet->imports.length; ++i) {
        katana_print_rule(parser, sheet->imports.data[i]);
    }
    for (size_t i = 0; i < sheet->namespaces.length; ++i) {
        katana_print_rule(parser, sheet->namespaces.data[i]);
    }
    for (size_t i = 0; i < sheet->rules.length; ++i) {
        katana_print_rule(parser, sheet->rules.data[i]);
    }
    katana_print("\n");
}

void katana_print_rule (KatanaParser *parser, KatanaRule *rule) {
    if (nullptr == rule) {
        return;
    }

    switch (rule->type) {
        case KatanaRuleStyle:
            katana_print_style_rule(parser, (KatanaStyleRule *) rule);
            break;
        case KatanaRuleImport:
            katana_print_import_rule(parser, (KatanaImportRule *) rule);
            break;
        case KatanaRuleNamespace:
            katana_print_namespace_rule(parser, (KatanaNamespaceRule *) rule);
            break;
        case KatanaRuleFontFace:
            katana_print_font_face_rule(parser, (KatanaFontFaceRule *) rule);
            break;
        case KatanaRuleKeyframes:
            katana_print_keyframes_rule(parser, (KatanaKeyframesRule *) rule);
            break;
        case KatanaRuleMedia:
            katana_print_media_rule(parser, (KatanaMediaRule *) rule);
            break;
        case KatanaRuleSupports:
            katana_print_supports_rule(parser, (KatanaSupportsRule *) rule);
            break;
        case KatanaRuleLayer:
            katana_print_layer_rule(parser, (KatanaLayerRule *) rule);
            break;
        case KatanaRuleContainer:
            katana_print_container_rule(parser, (KatanaContainerRule *) rule);
            break;
        case KatanaRuleScope:
            katana_print_scope_rule(parser, (KatanaScopeRule *) rule);
            break;
        case KatanaRuleProperty:
            katana_print_property_rule(parser, (KatanaPropertyRule *) rule);
            break;
        case KatanaRuleStartingStyle:
            katana_print_starting_style_rule(parser, (KatanaStartingStyleRule *) rule);
            break;
        case KatanaRulePage:
            katana_print_page_rule(parser, (KatanaPageRule *) rule);
            break;
        case KatanaRulePageMargin:
            katana_print_page_margin_rule(parser, (KatanaPageMarginRule *) rule);
            break;
        case KatanaRuleCounterStyle:
            katana_print_counter_style_rule(parser, (KatanaCounterStyleRule *) rule);
            break;
        case KatanaRulePositionTry:
            katana_print_position_try_rule(parser, (KatanaPositionTryRule *) rule);
            break;
        case KatanaRuleViewTransition:
            katana_print_view_transition_rule(parser, (KatanaViewTransitionRule *) rule);
            break;
        case KatanaRuleFontPaletteValues:
            katana_print_font_palette_values_rule(parser, (KatanaFontPaletteValuesRule *) rule);
            break;
        case KatanaRuleFontFeatureValues:
            katana_print_font_feature_values_rule(parser, (KatanaFontFeatureValuesRule *) rule);
            break;
        case KatanaRuleFontFeatureBlock:
            katana_print_font_feature_block_rule(parser, (KatanaFontFeatureBlockRule *) rule);
            break;
        case KatanaRuleUnknown:
            if (nullptr != rule->name) {
                katana_print("%s\n", rule->name);
            }
            break;
    }
}

static bool katana_uri_needs_quotes (const char *s) {
    if (nullptr == s)
        return false;
    for (const unsigned char *p = (const unsigned char *) s; *p != '\0'; ++p) {
        if (*p <= 0x20 || *p == 0x7f ||
            *p == '"' || *p == '\'' || *p == '(' || *p == ')' || *p == '\\') {
            return true;
        }
    }
    return false;
}

static void katana_append_uri_value (KatanaParser *parser, const char *uri, KatanaParserString *buffer) {
    katana_string_append_characters(parser, "url(", buffer);
    if (nullptr != uri) {
        if (katana_uri_needs_quotes(uri)) {
            katana_string_append_css_string(parser, uri, buffer);
        } else {
            katana_string_append_characters(parser, uri, buffer);
        }
    }
    katana_string_append_char(parser, ')', buffer);
}

void katana_print_namespace_rule (KatanaParser *parser, KatanaNamespaceRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@namespace");
    if (nullptr != rule->prefix && rule->prefix[0] != '\0')
        katana_print(" %s", rule->prefix);
    KatanaParserString uri_buf;
    katana_string_init(parser, &uri_buf);
    katana_append_uri_value(parser, rule->uri, &uri_buf);
    const char *uri = katana_string_to_characters(parser, &uri_buf);
    katana_parser_deallocate(parser, (void *) uri_buf.data);
    if (nullptr != uri) {
        katana_print(" %s", uri);
        katana_parser_deallocate(parser, (void *) uri);
    }
    katana_print(";\n");
}

void katana_print_import_rule (KatanaParser *parser, KatanaImportRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@%s ", rule->base.name ? rule->base.name : "import");
    KatanaParserString uri_buf;
    katana_string_init(parser, &uri_buf);
    katana_append_uri_value(parser, rule->href, &uri_buf);
    const char *uri = katana_string_to_characters(parser, &uri_buf);
    katana_parser_deallocate(parser, (void *) uri_buf.data);
    if (nullptr != uri) {
        katana_print("%s", uri);
        katana_parser_deallocate(parser, (void *) uri);
    }
    if (nullptr != rule->layer) {
        if (rule->layer[0] != '\0')
            katana_print(" layer(%s)", rule->layer);
        else
            katana_print(" layer");
    }
    if (nullptr != rule->supports && rule->supports[0] != '\0') {
        katana_print(" supports(%s)", rule->supports);
    }
    if (nullptr != rule->medias && rule->medias->length > 0) {
        katana_print(" ");
        katana_print_media_list(parser, rule->medias);
    }
    katana_print(";\n");
}

static bool katana_is_ident_start (unsigned char c) {
    return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80;
}

static bool katana_is_ident_char (unsigned char c) {
    return katana_is_ident_start(c) || (c >= '0' && c <= '9') || c == '-';
}

static bool katana_is_bare_css_ident (const char *s) {
    if (nullptr == s || s[0] == '\0')
        return false;
    const unsigned char *p = (const unsigned char *) s;
    if (p[0] == '-' && p[1] == '-') {
        p += 2;
        if (*p == '\0')
            return false;
    } else {
        if (*p == '-')
            ++p;
        if (!katana_is_ident_start(*p))
            return false;
        ++p;
    }
    for (; *p != '\0'; ++p) {
        if (!katana_is_ident_char(*p))
            return false;
    }
    return true;
}

void katana_print_keyframes_rule (KatanaParser *parser, KatanaKeyframesRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@%s ", rule->base.name ? rule->base.name : "keyframes");
    if (nullptr == rule->name) {
        katana_print(" {\n");
    } else if (katana_is_bare_css_ident(rule->name)) {
        katana_print("%s {\n", rule->name);
    } else {
        KatanaParserString name_buf;
        katana_string_init(parser, &name_buf);
        katana_string_append_css_string(parser, rule->name, &name_buf);
        const char *quoted = katana_string_to_characters(parser, &name_buf);
        katana_parser_deallocate(parser, (void *) name_buf.data);
        if (nullptr != quoted) {
            katana_print("%s {\n", quoted);
            katana_parser_deallocate(parser, (void *) quoted);
        } else {
            katana_print(" {\n");
        }
    }
    if (nullptr != rule->keyframes) {
        for (size_t i = 0; i < rule->keyframes->length; ++i) {
            katana_print_keyframe(parser, rule->keyframes->data[i]);
        }
    }
    katana_print("}\n");
}

void katana_print_keyframe (KatanaParser *parser, KatanaKeyframe *keyframe) {
    if (nullptr == keyframe)
        return;

    if (nullptr != keyframe->selectors) {
        for (size_t i = 0; i < keyframe->selectors->length; ++i) {
            KatanaValue *value = keyframe->selectors->data[i];
            if (nullptr != value && nullptr != value->raw &&
                (value->unit == KATANA_VALUE_NUMBER || value->unit == KATANA_VALUE_PERCENTAGE ||
                 value->unit == KATANA_VALUE_IDENT)) {
                katana_print("%s", value->raw);
            }
            if (i != keyframe->selectors->length - 1) {
                katana_print(", ");
            }
        }
    }
    katana_print(" {\n");
    katana_print_declaration_list(parser, keyframe->declarations);
    katana_print("}\n");
}

void katana_print_media_query_exp (KatanaParser *parser, KatanaMediaQueryExp *exp) {
    if (nullptr == exp)
        return;

    katana_print("(");
    if (exp->is_range && nullptr != exp->raw) {
        katana_print("%s", exp->raw);
    } else {
        if (nullptr != exp->feature) {
            katana_print("%s", exp->feature);
        }
        if (exp->values && exp->values->length) {
            const char *str = katana_stringify_value_list(parser, exp->values);
            if (nullptr != str) {
                katana_print(": %s", str);
                katana_parser_deallocate(parser, (void *) str);
            }
        }
    }
    katana_print(")");
}

void katana_print_media_query (KatanaParser *parser, KatanaMediaQuery *query) {
    if (nullptr == query)
        return;

    switch (query->restrictor) {
        case KatanaMediaQueryRestrictorOnly:
            katana_print("only ");
            break;
        case KatanaMediaQueryRestrictorNot:
            katana_print("not ");
            break;
        case KatanaMediaQueryRestrictorNone:
            break;
    }

    if (nullptr == query->expressions || 0 == query->expressions->length) {
        if (nullptr != query->type) {
            katana_print("%s", query->type);
        } else if (query->restrictor != KatanaMediaQueryRestrictorNone) {
            katana_print("all");
        }
        return;
    }

    if (nullptr != query->type && katana_ascii_strcasecmp(query->type, "all") != 0) {
        katana_print("%s and ", query->type);
    } else if (query->restrictor != KatanaMediaQueryRestrictorNone) {
        if (nullptr != query->type) {
            katana_print("%s and ", query->type);
        } else if (query->expressions->length > 1) {
            katana_print("all and ");
        }
    }

    katana_print_media_query_exp(parser, query->expressions->data[0]);

    for (size_t i = 1; i < query->expressions->length; ++i) {
        KatanaMediaQueryExp *exp = query->expressions->data[i];
        katana_print("%s", (nullptr != exp && exp->is_or) ? " or " : " and ");
        katana_print_media_query_exp(parser, exp);
    }
}

void katana_print_media_list (KatanaParser *parser, KatanaArray *medias) {
    if (nullptr == medias)
        return;

    bool first = true;
    for (size_t i = 0; i < medias->length; ++i) {
        if (!first)
            katana_print(", ");
        else
            first = false;
        katana_print_media_query(parser, (KatanaMediaQuery *) medias->data[i]);
    }
}

void katana_print_media_rule (KatanaParser *parser, KatanaMediaRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@%s", rule->base.name ? rule->base.name : "media");

    if (nullptr != rule->medias && rule->medias->length > 0) {
        katana_print(" ");
        katana_print_media_list(parser, rule->medias);
    }

    if (nullptr != rule->rules || nullptr != rule->declarations) {
        katana_print(" {\n");
        if (nullptr != rule->declarations && rule->declarations->length > 0)
            katana_print_declaration_list(parser, rule->declarations);
        if (nullptr != rule->rules) {
            for (size_t i = 0; i < rule->rules->length; ++i) {
                katana_print_rule(parser, rule->rules->data[i]);
            }
        }
        katana_print("}\n");
    } else {
        katana_print(";\n");
    }
}

void katana_print_supports_rule (KatanaParser *parser, KatanaSupportsRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@%s", rule->base.name ? rule->base.name : "supports");
    if (nullptr != rule->condition && rule->condition[0] != '\0') {
        katana_print(" %s", rule->condition);
    }
    if (nullptr != rule->rules || nullptr != rule->declarations) {
        katana_print(" {\n");
        if (nullptr != rule->declarations && rule->declarations->length > 0)
            katana_print_declaration_list(parser, rule->declarations);
        if (nullptr != rule->rules) {
            for (size_t i = 0; i < rule->rules->length; ++i) {
                katana_print_rule(parser, rule->rules->data[i]);
            }
        }
        katana_print("}\n");
    } else {
        katana_print(";\n");
    }
}

void katana_print_layer_rule (KatanaParser *parser, KatanaLayerRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@%s", rule->base.name ? rule->base.name : "layer");
    if (nullptr != rule->names && rule->names->length > 0) {
        katana_print(" ");
        for (size_t i = 0; i < rule->names->length; ++i) {
            if (i > 0)
                katana_print(", ");
            const char *name = rule->names->data[i];
            katana_print("%s", name ? name : "");
        }
    }
    if (nullptr != rule->rules || nullptr != rule->declarations) {
        katana_print(" {\n");
        if (nullptr != rule->declarations && rule->declarations->length > 0)
            katana_print_declaration_list(parser, rule->declarations);
        if (nullptr != rule->rules) {
            for (size_t i = 0; i < rule->rules->length; ++i) {
                katana_print_rule(parser, rule->rules->data[i]);
            }
        }
        katana_print("}\n");
    } else {
        katana_print(";\n");
    }
}

void katana_print_container_rule (KatanaParser *parser, KatanaContainerRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@container");
    if (nullptr != rule->name && rule->name[0] != '\0')
        katana_print(" %s", rule->name);
    if (nullptr != rule->condition && rule->condition[0] != '\0')
        katana_print(" %s", rule->condition);
    katana_print(" {\n");
    if (nullptr != rule->declarations && rule->declarations->length > 0)
        katana_print_declaration_list(parser, rule->declarations);
    if (nullptr != rule->rules) {
        for (size_t i = 0; i < rule->rules->length; ++i)
            katana_print_rule(parser, rule->rules->data[i]);
    }
    katana_print("}\n");
}

void katana_print_scope_rule (KatanaParser *parser, KatanaScopeRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@scope");
    if (nullptr != rule->root && rule->root->length > 0) {
        katana_print(" (");
        katana_print_selector_list(parser, rule->root);
        katana_print(")");
    }
    if (nullptr != rule->limit && rule->limit->length > 0) {
        katana_print(" to (");
        katana_print_selector_list(parser, rule->limit);
        katana_print(")");
    }
    katana_print(" {\n");
    if (nullptr != rule->declarations && rule->declarations->length > 0)
        katana_print_declaration_list(parser, rule->declarations);
    if (nullptr != rule->rules) {
        for (size_t i = 0; i < rule->rules->length; ++i)
            katana_print_rule(parser, rule->rules->data[i]);
    }
    katana_print("}\n");
}

void katana_print_property_rule (KatanaParser *parser, KatanaPropertyRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@property %s {\n", rule->name ? rule->name : "");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_print_starting_style_rule (KatanaParser *parser, KatanaStartingStyleRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@starting-style {\n");
    if (nullptr != rule->declarations && rule->declarations->length > 0)
        katana_print_declaration_list(parser, rule->declarations);
    if (nullptr != rule->rules) {
        for (size_t i = 0; i < rule->rules->length; ++i)
            katana_print_rule(parser, rule->rules->data[i]);
    }
    katana_print("}\n");
}

void katana_print_page_margin_rule (KatanaParser *parser, KatanaPageMarginRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("%s {\n", rule->base.name ? rule->base.name : "@top-center");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_print_page_rule (KatanaParser *parser, KatanaPageRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@page");
    if (nullptr != rule->selector && rule->selector[0] != '\0')
        katana_print(" %s", rule->selector);
    katana_print(" {\n");
    if (nullptr != rule->declarations && rule->declarations->length > 0)
        katana_print_declaration_list(parser, rule->declarations);
    if (nullptr != rule->margin_rules) {
        for (size_t i = 0; i < rule->margin_rules->length; ++i)
            katana_print_rule(parser, rule->margin_rules->data[i]);
    }
    katana_print("}\n");
}

void katana_print_counter_style_rule (KatanaParser *parser, KatanaCounterStyleRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@counter-style %s {\n", rule->name ? rule->name : "");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_print_position_try_rule (KatanaParser *parser, KatanaPositionTryRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@position-try %s {\n", rule->name ? rule->name : "");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_print_view_transition_rule (KatanaParser *parser, KatanaViewTransitionRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@view-transition {\n");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_print_font_palette_values_rule (KatanaParser *parser, KatanaFontPaletteValuesRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@font-palette-values %s {\n", rule->name ? rule->name : "");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_print_font_feature_block_rule (KatanaParser *parser, KatanaFontFeatureBlockRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("%s {\n", rule->base.name ? rule->base.name : "@stylistic");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_print_font_feature_values_rule (KatanaParser *parser, KatanaFontFeatureValuesRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@font-feature-values");
    if (nullptr != rule->families && rule->families->length > 0) {
        katana_print(" ");
        for (size_t i = 0; i < rule->families->length; ++i) {
            if (i > 0)
                katana_print(", ");
            const char *fam = rule->families->data[i];
            katana_print("%s", fam ? fam : "");
        }
    }
    katana_print(" {\n");
    if (nullptr != rule->rules) {
        for (size_t i = 0; i < rule->rules->length; ++i)
            katana_print_rule(parser, rule->rules->data[i]);
    }
    katana_print("}\n");
}

void katana_print_selector (KatanaParser *parser, KatanaSelector *selector) {
    if (nullptr == selector)
        return;

    KatanaParserString *string = katana_selector_to_string(parser, selector, nullptr);
    if (nullptr == string)
        return;
    const char *text = katana_string_to_characters(parser, string);
    katana_parser_deallocate(parser, (void *) string->data);
    katana_parser_deallocate(parser, (void *) string);
    if (nullptr != text) {
        katana_print("%s", text);
        katana_parser_deallocate(parser, (void *) text);
    }
}

void katana_print_selector_list (KatanaParser *parser, KatanaArray *selectors) {
    if (nullptr == selectors)
        return;

    for (size_t i = 0; i < selectors->length; ++i) {
        katana_print_selector(parser, selectors->data[i]);
        if (i != selectors->length - 1) {
            katana_print(",\n");
        }
    }
}

void katana_print_style_rule (KatanaParser *parser, KatanaStyleRule *rule) {
    if (nullptr == rule)
        return;

    katana_print_selector_list(parser, rule->selectors);
    katana_print(" {\n");

    if (nullptr != rule->declarations && rule->declarations->length > 0) {
        katana_print_declaration_list(parser, rule->declarations);
    } else if (nullptr == rule->rules || 0 == rule->rules->length) {
        katana_print("  /*no rule*/\n");
    }

    if (nullptr != rule->rules) {
        for (size_t i = 0; i < rule->rules->length; ++i) {
            katana_print_rule(parser, rule->rules->data[i]);
        }
    }

    katana_print("}\n");
}

void katana_print_declaration (KatanaParser *parser, KatanaDeclaration *decl) {
    if (nullptr == decl)
        return;

    const char *str = katana_stringify_value_list(parser, decl->values);
    katana_print("%s: %s", decl->property ? decl->property : "", str ? str : "");
    katana_parser_deallocate(parser, (void *) str);
    if (decl->important) {
        katana_print(" !important");
    }
}

void katana_print_declaration_list (KatanaParser *parser, KatanaArray *declarations) {
    if (nullptr == declarations)
        return;

    for (size_t i = 0; i < declarations->length; ++i) {
        katana_print("  ");
        katana_print_declaration(parser, declarations->data[i]);
        katana_print(";\n");
    }
}

void katana_print_value_list (KatanaParser *parser, KatanaArray *values) {
    if (nullptr == values)
        return;

    const char *str = katana_stringify_value_list(parser, values);
    if (nullptr != str) {
        katana_print("%s", str);
        katana_parser_deallocate(parser, (void *) str);
    }
}

void katana_print_font_face_rule (KatanaParser *parser, KatanaFontFaceRule *rule) {
    if (nullptr == rule)
        return;

    katana_print("@%s {\n", rule->base.name ? rule->base.name : "font-face");
    katana_print_declaration_list(parser, rule->declarations);
    katana_print("}\n");
}

void katana_dump_output_to_file (const KatanaOutput *output, FILE *stream) {
    if (nullptr == output || nullptr == stream)
        return;

    KatanaArena *arena = katana_arena_create();
    if (nullptr == arena)
        return;
    KatanaParser parser = {};
    parser.arena = arena;

    FILE *prev = g_dump_stream;
    g_dump_stream = stream;

    switch (output->mode) {
        case KatanaParserModeStylesheet:
            katana_print_stylesheet(&parser, output->stylesheet);
            break;
        case KatanaParserModeRule:
            katana_print_rule(&parser, output->rule);
            break;
        case KatanaParserModeKeyframeRule:
            katana_print_keyframe(&parser, output->keyframe);
            break;
        case KatanaParserModeKeyframeKeyList:
            katana_print_value_list(&parser, output->keyframe_keys);
            break;
        case KatanaParserModeMediaList:
            katana_print_media_list(&parser, output->medias);
            break;
        case KatanaParserModeValue:
            katana_print_value_list(&parser, output->values);
            break;
        case KatanaParserModeSelector:
            katana_print_selector_list(&parser, output->selectors);
            break;
        case KatanaParserModeDeclarationList:
            katana_print_declaration_list(&parser, output->declarations);
            break;
        case KatanaParserModeDeclaration:
            katana_print_declaration(&parser, output->declaration);
            break;
    }
    katana_print("\n");

    g_dump_stream = prev;
    katana_arena_destroy(arena);
}

KatanaOutput *katana_dump_output (KatanaOutput *output) {
    katana_dump_output_to_file(output, stdout);
    return output;
}


static void katana_stringify_value_list_into (KatanaParser *parser, KatanaArray *values, KatanaParserString *buffer) {
    if (nullptr == values)
        return;
    for (size_t i = 0; i < values->length; ++i) {
        KatanaValue *value = values->data[i];
        KatanaValue *prev = i > 0 ? values->data[i - 1] : nullptr;
        if (nullptr != value && value->unit == KATANA_VALUE_PARSER_OPERATOR && value->iValue == '-') {
            bool is_unary = (i == 0) ||
                            (nullptr != prev && prev->unit == KATANA_VALUE_PARSER_OPERATOR && prev->iValue != ')');
            katana_string_append_characters(parser, is_unary ? "-" : " - ", buffer);
        } else {
            katana_stringify_value_into(parser, value, buffer);
        }
        if (i + 1 < values->length) {
            KatanaValue *next = values->data[i + 1];
            if (nullptr != value && nullptr != next &&
                value->unit != KATANA_VALUE_PARSER_OPERATOR &&
                (next->unit != KATANA_VALUE_PARSER_OPERATOR || next->iValue == '!')) {
                katana_string_append_char(parser, ' ', buffer);
            }
        }
    }
}

static const char *katana_stringify_value_list (KatanaParser *parser, KatanaArray *values) {
    if (nullptr == values)
        return nullptr;
    KatanaArena *saved_arena = parser->arena;
    if (nullptr != parser->scratch) {
        parser->arena = parser->scratch;
    }
    KatanaParserString buffer;
    katana_string_init(parser, &buffer);
    katana_stringify_value_list_into(parser, values, &buffer);
    parser->arena = saved_arena;
    const char *str = katana_string_to_characters(parser, &buffer);
    katana_arena_reset(parser->scratch);
    return str;
}

static void katana_stringify_value_into (KatanaParser *parser, KatanaValue *value, KatanaParserString *buffer) {
    if (nullptr == value)
        return;

    switch (value->unit) {
        case KATANA_VALUE_NUMBER:
        case KATANA_VALUE_PERCENTAGE:
        case KATANA_VALUE_EMS:
        case KATANA_VALUE_EXS:
        case KATANA_VALUE_REMS:
        case KATANA_VALUE_CHS:
        case KATANA_VALUE_PX:
        case KATANA_VALUE_CM:
        case KATANA_VALUE_DPPX:
        case KATANA_VALUE_DPI:
        case KATANA_VALUE_DPCM:
        case KATANA_VALUE_MM:
        case KATANA_VALUE_IN:
        case KATANA_VALUE_PT:
        case KATANA_VALUE_PC:
        case KATANA_VALUE_DEG:
        case KATANA_VALUE_RAD:
        case KATANA_VALUE_GRAD:
        case KATANA_VALUE_MS:
        case KATANA_VALUE_S:
        case KATANA_VALUE_HZ:
        case KATANA_VALUE_KHZ:
        case KATANA_VALUE_TURN:
        case KATANA_VALUE_VW:
        case KATANA_VALUE_VH:
        case KATANA_VALUE_VMIN:
        case KATANA_VALUE_VMAX:
        case KATANA_VALUE_FR:
        case KATANA_VALUE_SVW:
        case KATANA_VALUE_SVH:
        case KATANA_VALUE_SVI:
        case KATANA_VALUE_SVB:
        case KATANA_VALUE_SVMIN:
        case KATANA_VALUE_SVMAX:
        case KATANA_VALUE_LVW:
        case KATANA_VALUE_LVH:
        case KATANA_VALUE_LVI:
        case KATANA_VALUE_LVB:
        case KATANA_VALUE_LVMIN:
        case KATANA_VALUE_LVMAX:
        case KATANA_VALUE_DVW:
        case KATANA_VALUE_DVH:
        case KATANA_VALUE_DVI:
        case KATANA_VALUE_DVB:
        case KATANA_VALUE_DVMIN:
        case KATANA_VALUE_DVMAX:
        case KATANA_VALUE_VI:
        case KATANA_VALUE_VB:
        case KATANA_VALUE_CQW:
        case KATANA_VALUE_CQH:
        case KATANA_VALUE_CQI:
        case KATANA_VALUE_CQB:
        case KATANA_VALUE_CQMIN:
        case KATANA_VALUE_CQMAX:
        case KATANA_VALUE_LH:
        case KATANA_VALUE_RLH:
        case KATANA_VALUE_CAP:
        case KATANA_VALUE_RCAP:
        case KATANA_VALUE_IC:
        case KATANA_VALUE_RIC:
        case KATANA_VALUE_REX:
        case KATANA_VALUE_RCH:
        case KATANA_VALUE_Q:
            if (value->raw)
                katana_string_append_characters(parser, value->raw, buffer);
            break;
        case KATANA_VALUE_IDENT:
            if (value->string)
                katana_string_append_css_ident(parser, value->string, buffer);
            break;
        case KATANA_VALUE_DIMENSION:
        case KATANA_VALUE_UNICODE_RANGE:
            if (value->string)
                katana_string_append_characters(parser, value->string, buffer);
            break;
        case KATANA_VALUE_STRING:
            katana_string_append_css_string(parser, value->string, buffer);
            break;
        case KATANA_VALUE_PARSER_FUNCTION:
            if (value->function) {
                if (value->function->name)
                    katana_string_append_characters(parser, value->function->name, buffer);
                katana_stringify_value_list_into(parser, value->function->args, buffer);
                katana_string_append_char(parser, ')', buffer);
            }
            break;
        case KATANA_VALUE_PARSER_OPERATOR: {
            switch (value->iValue) {
                case ',':
                    katana_string_append_characters(parser, ", ", buffer);
                    break;
                case '(':
                case ')':
                case '=':
                case '!':
                case ';':
                case ':':
                case '.':
                    katana_string_append_char(parser, (char) value->iValue, buffer);
                    break;
                default:
                    katana_string_append_char(parser, ' ', buffer);
                    katana_string_append_char(parser, (char) value->iValue, buffer);
                    katana_string_append_char(parser, ' ', buffer);
                    break;
            }
            break;
        }
        case KATANA_VALUE_PARSER_LIST:
            katana_string_append_char(parser, '(', buffer);
            katana_stringify_value_list_into(parser, value->list, buffer);
            katana_string_append_char(parser, ')', buffer);
            break;
        case KATANA_VALUE_PARSER_BRACKET_LIST:
            katana_string_append_char(parser, '[', buffer);
            katana_stringify_value_list_into(parser, value->list, buffer);
            katana_string_append_char(parser, ']', buffer);
            break;
        case KATANA_VALUE_PARSER_BRACE_BLOCK:
            katana_string_append_char(parser, '{', buffer);
            if (nullptr != value->list && value->list->length > 0) {
                katana_string_append_char(parser, ' ', buffer);
                katana_stringify_value_list_into(parser, value->list, buffer);
                katana_string_append_char(parser, ' ', buffer);
            }
            katana_string_append_char(parser, '}', buffer);
            break;
        case KATANA_VALUE_PARSER_HEXCOLOR:
            katana_string_append_char(parser, '#', buffer);
            if (value->string)
                katana_string_append_characters(parser, value->string, buffer);
            break;
        case KATANA_VALUE_URI:
            katana_append_uri_value(parser, value->string, buffer);
            break;
        default:
            break;
    }
}
