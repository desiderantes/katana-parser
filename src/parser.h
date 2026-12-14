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

#pragma once

#include <stdio.h>
#include <stdlib.h>
#include "katana.lex.h"

#define KATANA_FLEX_DEBUG            0
#define KATANA_BISON_DEBUG           0
#define KATANA_PARSER_DEBUG          0
#define KATANA_PARSER_LOG_ENABLE     0


struct KatanaInternalOutput;

typedef struct KatanaInternalParser {
    // Chunked bump arena owned by output.
    KatanaArena *arena;
    KatanaArena *scratch;

    // Output for the parse.
    struct KatanaInternalOutput *output;

    // The flex tokenizer info
    yyscan_t *scanner;

    // The floating declarations & nested rules
    KatanaArray *parsed_declarations;
    KatanaArray *parsed_nested_rules;
    KatanaArray *decl_stack;
    KatanaArray *nested_rule_stack;
#if KATANA_PARSER_DEBUG
    // The floating selectors
    KatanaArray *parsed_selectors;
#endif // #if KATANA_PARSER_DEBUG

    KatanaSourcePosition *position;
    int cursor_line;
    int cursor_column;
    int prev_sig_token;
    int brace_depth;
    bool has_non_import_rule;
    bool has_non_namespace_rule;
    KatanaParserString default_namespace;
} KatanaParser;


KatanaArray *katana_new_array (KatanaParser *parser);


KatanaStylesheet *katana_new_stylesheet (KatanaParser *parser);

void katana_parser_reset_declarations (KatanaParser *parser);


KatanaRule *katana_new_namespace_rule (KatanaParser *parser, const KatanaParserString *prefix,
                                       const KatanaParserString *uri);


KatanaRule *katana_new_font_face (KatanaParser *parser);


KatanaRule *katana_new_keyframes_rule (KatanaParser *parser, KatanaParserString *name, KatanaArray *keyframes,
                                       bool isPrefixed);

KatanaKeyframe *katana_new_keyframe(KatanaParser * parser, KatanaArray * selectors);

KatanaArray *katana_new_Keyframe_list (KatanaParser *parser);

void katana_keyframe_rule_list_add(KatanaParser * parser, KatanaKeyframe * keyframe, KatanaArray * list);


void katana_set_charset(KatanaParser * parser, KatanaParserString * charset);


KatanaRule *katana_new_import_rule (KatanaParser *parser, KatanaParserString *href,
                                    const KatanaParserString *layer, const KatanaParserString *supports,
                                    KatanaArray *media);


KatanaValue *katana_new_value (KatanaParser *parser);

KatanaValue *katana_new_dimension_value (KatanaParser *parser, KatanaParserNumber *value, KatanaValueUnit unit);

KatanaValue *katana_new_number_value (KatanaParser *parser, int sign, KatanaParserNumber *value, KatanaValueUnit unit);

KatanaValue *katana_new_operator_value (KatanaParser *parser, int value);

KatanaValue *katana_new_ident_value(KatanaParser * parser, KatanaParserString * value);
KatanaValue *katana_new_function_value(KatanaParser * parser, KatanaParserString * name, KatanaArray * args);
KatanaValue *katana_new_list_value(KatanaParser * parser, KatanaArray * list);
KatanaValue *katana_new_bracket_list_value(KatanaParser * parser, KatanaArray * list);
KatanaValue *katana_new_brace_block_value(KatanaParser * parser, KatanaArray * list);

void katana_value_set_string(KatanaParser * parser, KatanaValue * value, KatanaParserString * string);

void katana_value_set_sign (KatanaParser *parser, KatanaValue *value, int sign);


KatanaArray *katana_new_value_list (KatanaParser *parser);

void katana_value_list_add(KatanaParser * parser, KatanaValue * value, KatanaArray * list);

void katana_value_list_insert (KatanaParser *parser, KatanaValue *value, size_t index, KatanaArray *list);

void katana_value_list_steal_values(KatanaParser * parser, KatanaArray * values, KatanaArray * list);


KatanaRule *katana_new_media_rule(KatanaParser * parser, KatanaArray * medias, KatanaArray * rules);
KatanaRule *katana_new_supports_rule(KatanaParser * parser, KatanaParserString * condition, KatanaArray * rules);
KatanaRule *katana_new_layer_rule(KatanaParser * parser, KatanaArray * names, KatanaArray * rules);

KatanaRule *katana_new_container_rule (KatanaParser *parser, const KatanaParserString *name,
                                       const KatanaParserString *condition, KatanaArray *rules);

KatanaRule *katana_new_scope_rule(KatanaParser * parser, KatanaArray * root, KatanaArray * limit, KatanaArray * rules);

KatanaRule *katana_new_property_rule (KatanaParser *parser, const KatanaParserString *name);

KatanaRule *katana_new_starting_style_rule(KatanaParser * parser, KatanaArray * rules);

KatanaRule *katana_new_page_margin_rule (KatanaParser *parser, const KatanaParserString *at_name);

KatanaRule *katana_new_page_rule (KatanaParser *parser, const KatanaParserString *selector);

KatanaRule *katana_new_counter_style_rule (KatanaParser *parser, const KatanaParserString *name);

KatanaRule *katana_new_position_try_rule (KatanaParser *parser, const KatanaParserString *name);

KatanaRule *katana_new_view_transition_rule (KatanaParser *parser);

KatanaRule *katana_new_font_palette_values_rule (KatanaParser *parser, const KatanaParserString *name);

KatanaRule *katana_new_font_feature_block_rule (KatanaParser *parser, const KatanaParserString *at_name);

KatanaRule *katana_new_font_feature_values_rule(KatanaParser * parser, KatanaArray * families, KatanaArray * rules);

KatanaRule *katana_new_nested_media_rule(KatanaParser * parser, KatanaArray * medias);
KatanaRule *katana_new_nested_supports_rule(KatanaParser * parser, KatanaParserString * condition);
KatanaRule *katana_new_nested_layer_rule(KatanaParser * parser, KatanaArray * names);

KatanaRule *katana_new_nested_container_rule (KatanaParser *parser, const KatanaParserString *name,
                                              const KatanaParserString *condition);

KatanaRule *katana_new_nested_scope_rule(KatanaParser * parser, KatanaArray * root, KatanaArray * limit);

KatanaRule *katana_new_nested_starting_style_rule (KatanaParser *parser);

void katana_push_style_body (KatanaParser *parser);

void katana_pop_style_body(KatanaParser * parser, KatanaArray * *out_decls, KatanaArray * *out_rules);
void katana_add_nested_rule(KatanaParser * parser, KatanaRule * rule);

KatanaSelector *katana_prepend_combinator_to_selector (KatanaParser *parser, KatanaSelectorRelation rel,
                                                       KatanaSelector *sel);

KatanaParserString katana_concat_strings3 (KatanaParser *parser, const KatanaParserString *a,
                                           const char *mid, const KatanaParserString *b);

KatanaParserString katana_wrap_string (KatanaParser *parser, const char *prefix,
                                       const KatanaParserString *mid, const char *suffix);

KatanaParserString katana_supports_decl_to_string (KatanaParser *parser, const KatanaParserString *prop,
                                                   KatanaArray *values, bool important);

KatanaParserString katana_supports_selector_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                       KatanaArray *selectors);

KatanaParserString katana_supports_func_arg_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                       const KatanaParserString *arg, bool is_string);

KatanaParserString katana_container_style_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                     const KatanaParserString *inner);

KatanaParserString katana_container_style_prop_to_string (KatanaParser *parser, const KatanaParserString *prop,
                                                          KatanaArray *values, bool important);

KatanaParserString katana_media_query_exp_to_string(KatanaParser * parser, KatanaMediaQueryExp * exp);

KatanaParserString katana_general_func_to_string (KatanaParser *parser, const KatanaParserString *fn,
                                                  KatanaArray *values);

KatanaValue *katana_new_keyframe_timeline_value (KatanaParser *parser, const KatanaParserString *name,
                                                 int sign, const KatanaParserNumber *pct);

KatanaParserString katana_format_pseudo_arg (KatanaParser *parser, const KatanaParserString *str, bool is_string);

KatanaParserString katana_format_page_pseudo (KatanaParser *parser, const KatanaParserString *ident);

KatanaMediaQueryExp *katana_new_media_query_range_exp (KatanaParser *parser, KatanaParserString *feature,
                                                       KatanaArray *values, const KatanaParserString *raw);

KatanaMediaQueryExp *katana_new_media_query_paren_exp (KatanaParser *parser, KatanaArray *exps, bool negate);

KatanaParserString katana_media_range_left_to_string (KatanaParser *parser, KatanaArray *left,
                                                      const KatanaParserString *op,
                                                      const KatanaParserString *feature);

KatanaParserString katana_media_range_right_to_string (KatanaParser *parser, const KatanaParserString *feature,
                                                       const KatanaParserString *op, KatanaArray *right);

KatanaParserString katana_media_range_between_to_string (KatanaParser *parser, KatanaArray *left,
                                                         const KatanaParserString *op1,
                                                         const KatanaParserString *feature,
                                                         const KatanaParserString *op2,
                                                         KatanaArray *right);


KatanaArray *katana_new_media_list (KatanaParser *parser);

void katana_media_list_add(KatanaParser * parser, KatanaMediaQuery * media_query, KatanaArray * medias);


KatanaMediaQuery *katana_new_media_query (KatanaParser *parser, KatanaMediaQueryRestrictor r, KatanaParserString *type,
                                          KatanaArray *exps);


// i.e. (min-width: 960px)
KatanaMediaQueryExp *katana_new_media_query_exp(KatanaParser * parser, KatanaParserString * feature,
                                                KatanaArray * values);


KatanaArray *katana_new_media_query_exp_list (KatanaParser *parser);

void katana_media_query_exp_list_add(KatanaParser * parser, KatanaMediaQueryExp * exp, KatanaArray * list);


KatanaArray *katana_new_rule_list (KatanaParser *parser);

KatanaArray *katana_rule_list_add(KatanaParser * parser, KatanaRule * rule, KatanaArray * rule_list);


KatanaRule *katana_new_style_rule(KatanaParser * parser, KatanaArray * selectors);
KatanaRule *katana_new_unknown_rule(KatanaParser * parser, KatanaParserString * name);


bool katana_new_declaration (KatanaParser *parser, KatanaParserString *name, bool important, KatanaArray *values);


KatanaQualifiedName *katana_new_qualified_name (KatanaParser *parser, const KatanaParserString *prefix,
                                                const KatanaParserString *localName, const KatanaParserString *uri);

KatanaSelector *katana_new_selector (KatanaParser *parser);

KatanaSelector *katana_sink_floating_selector(KatanaParser * parser, KatanaSelector * selector);
KatanaSelector *katana_rewrite_specifier_with_element_name(KatanaParser * parser, KatanaParserString * tag,
                                                           KatanaSelector * specifier);
KatanaSelector *katana_rewrite_specifier_with_namespace_if_needed(KatanaParser * parser, KatanaSelector * specifier);
KatanaSelector *katana_rewrite_specifiers(KatanaParser * parser, KatanaSelector * specifiers,
                                          KatanaSelector * newSpecifier);

void katana_adopt_selector_list(KatanaParser * parser, KatanaArray * selectors, KatanaSelector * selector);

void katana_selector_append (KatanaParser *parser, KatanaSelector *selector, KatanaSelector *new_selector,
                             KatanaSelectorRelation relation);

void katana_selector_insert (KatanaParser *parser, KatanaSelector *selector, KatanaSelector *new_selector,
                             KatanaSelectorRelation before, KatanaSelectorRelation after);

KatanaArray *katana_new_selector_list (KatanaParser *parser);

void katana_selector_list_add(KatanaParser * parser, KatanaSelector * selector, KatanaArray * list);

void katana_selector_set_value(KatanaParser * parser, KatanaSelector * selector, KatanaParserString * value);
void katana_selector_set_argument(KatanaParser * parser, KatanaSelector * selector, KatanaParserString * argument);

void katana_selector_set_argument_with_number (KatanaParser *parser, KatanaSelector *selector, int sign,
                                               KatanaParserNumber *value);

bool katana_parse_attribute_match_type (KatanaParser *parser, KatanaAttributeMatchType *type,
                                        const KatanaParserString *attr);

bool katana_selector_is_simple(KatanaParser * parser, KatanaSelector * selector);
void katana_selector_extract_pseudo_type(KatanaSelector * selector);


void katana_add_rule(KatanaParser * parser, KatanaRule * rule);


bool katana_string_is_function(KatanaParserString * string);


void katana_parse_internal_rule(KatanaParser * parser, KatanaRule * e);
void katana_parse_internal_keyframe_rule(KatanaParser * parser, KatanaKeyframe * e);
void katana_parse_internal_keyframe_key_list(KatanaParser * parser, KatanaArray * e);
void katana_parse_internal_value(KatanaParser * parser, KatanaArray * e);
void katana_parse_internal_media_list(KatanaParser * parser, KatanaArray * e);

void katana_parse_internal_declaration_list (KatanaParser *parser, bool e);

void katana_parse_internal_declaration (KatanaParser *parser, bool ok);

void katana_flush_internal_declarations (KatanaParser *parser);

void katana_parse_internal_selector(KatanaParser * parser, KatanaArray * e);


// Bison error
void katanaerror (KATANALTYPE *yyloc, void *scanner, KatanaParser *parser, char *);

void katana_record_comment (KatanaParser *parser, const char *text, size_t len, KATANALTYPE *loc);

// Bison parser location
KatanaSourcePosition *katana_parser_current_location(KatanaParser * parser, KATANALTYPE * yylloc);

// Log
void katana_parser_log (KatanaParser *parser, const char *format, ...);

void katana_parser_report_error (KatanaParser *parser, KatanaSourcePosition *pos, const char *, ...);

// print
void katana_print (const char *format, ...);

void katana_print_stylesheet(KatanaParser * parser, KatanaStylesheet * sheet);
void katana_print_rule(KatanaParser * parser, KatanaRule * rule);
void katana_print_namespace_rule(KatanaParser * parser, KatanaNamespaceRule * rule);
void katana_print_font_face_rule(KatanaParser * parser, KatanaFontFaceRule * rule);
void katana_print_import_rule(KatanaParser * parser, KatanaImportRule * rule);

void katana_print_media_query_exp(KatanaParser * parser, KatanaMediaQueryExp * exp);
void katana_print_media_query(KatanaParser * parser, KatanaMediaQuery * query);
void katana_print_media_list(KatanaParser * parser, KatanaArray * medias);
void katana_print_media_rule(KatanaParser * parser, KatanaMediaRule * rule);
void katana_print_supports_rule(KatanaParser * parser, KatanaSupportsRule * rule);
void katana_print_layer_rule(KatanaParser * parser, KatanaLayerRule * rule);
void katana_print_container_rule(KatanaParser * parser, KatanaContainerRule * rule);
void katana_print_scope_rule(KatanaParser * parser, KatanaScopeRule * rule);
void katana_print_property_rule(KatanaParser * parser, KatanaPropertyRule * rule);
void katana_print_starting_style_rule(KatanaParser * parser, KatanaStartingStyleRule * rule);
void katana_print_page_margin_rule(KatanaParser * parser, KatanaPageMarginRule * rule);
void katana_print_page_rule(KatanaParser * parser, KatanaPageRule * rule);
void katana_print_counter_style_rule(KatanaParser * parser, KatanaCounterStyleRule * rule);
void katana_print_position_try_rule(KatanaParser * parser, KatanaPositionTryRule * rule);
void katana_print_view_transition_rule(KatanaParser * parser, KatanaViewTransitionRule * rule);
void katana_print_font_palette_values_rule(KatanaParser * parser, KatanaFontPaletteValuesRule * rule);
void katana_print_font_feature_block_rule(KatanaParser * parser, KatanaFontFeatureBlockRule * rule);
void katana_print_font_feature_values_rule(KatanaParser * parser, KatanaFontFeatureValuesRule * rule);

void katana_print_keyframes_rule(KatanaParser * parser, KatanaKeyframesRule * rule);
void katana_print_keyframe(KatanaParser * parser, KatanaKeyframe * keyframe);

void katana_print_style_rule(KatanaParser * parser, KatanaStyleRule * rule);
void katana_print_selector(KatanaParser * parser, KatanaSelector * selector);
void katana_print_selector_list(KatanaParser * parser, KatanaArray * selectors);
void katana_print_declaration(KatanaParser * parser, KatanaDeclaration * decl);
void katana_print_declaration_list(KatanaParser * parser, KatanaArray * declarations);
void katana_print_value_list(KatanaParser * parser, KatanaArray * values);
