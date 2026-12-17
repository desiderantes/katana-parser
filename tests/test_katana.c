/*
 * Copyright © 2026 Mario Daniel Ruiz Saavedra <desiderantes93@gmail.com>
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
 * Author: Mario Daniel Ruiz Saavedra <desiderantes93@gmail.com>
 */

#include <assert.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "katana.h"

static KatanaOutput *parse_str (const char *css, KatanaParserMode mode) {
    KatanaOutput *out = katana_parse_string(css, mode);
    assert(out != nullptr);
    assert(out->mode == mode);
    return out;
}

static void test_stylesheet_rules (void) {
    const char *css =
            "@charset \"UTF-8\";\n"
            "@import url(\"reset.css\") screen and (min-width: 600px);\n"
            "body, #main > .card[data-id^=\"x\"]:nth-child(2n+1):not(.hidden) {\n"
            "  color: #ff00aa !important;\n"
            "  width: calc(100% - 20px);\n"
            "}\n"
            "@media only screen and (min-width: 768px) { .grid { display: flex; } }\n"
            "@keyframes spin { from { opacity: 0; } 50% { opacity: 0.5; } to { opacity: 1; } }\n"
            "@font-face { font-family: \"Inter\"; src: url(inter.woff2); }\n";

    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr);
    assert(out->stylesheet->imports.length == 1);
    assert(out->stylesheet->rules.length == 4);
    assert(out->errors.length == 0);

    KatanaImportRule *imp = out->stylesheet->imports.data[0];
    assert(imp->base.type == KatanaRuleImport);
    assert(strcmp(imp->href, "reset.css") == 0);
    assert(imp->medias != nullptr && imp->medias->length == 1);

    KatanaStyleRule *style = out->stylesheet->rules.data[0];
    assert(style->base.type == KatanaRuleStyle);
    assert(style->selectors->length == 2);
    assert(style->declarations->length == 2);

    KatanaDeclaration *d0 = style->declarations->data[0];
    assert(strcmp(d0->property, "color") == 0);
    assert(d0->important == true);

    KatanaMediaRule *media = out->stylesheet->rules.data[1];
    assert(media->base.type == KatanaRuleMedia);
    assert(media->rules->length == 1);

    KatanaKeyframesRule *kf = out->stylesheet->rules.data[2];
    assert(kf->base.type == KatanaRuleKeyframes);
    assert(strcmp(kf->name, "spin") == 0);
    assert(kf->keyframes->length == 3);

    KatanaFontFaceRule *ff = out->stylesheet->rules.data[3];
    assert(ff->base.type == KatanaRuleFontFace);
    assert(ff->declarations->length == 2);

    katana_destroy_output(out);
}

static void test_fragment_modes (void) {
    KatanaOutput *out = parse_str("div.card > h1::before { content: \"hi\"; }", KatanaParserModeRule);
    assert(out->rule != nullptr && out->rule->type == KatanaRuleStyle);
    katana_destroy_output(out);

    out = parse_str("50% { opacity: 0.5; }", KatanaParserModeKeyframeRule);
    assert(out->keyframe != nullptr && out->keyframe->declarations->length == 1);
    katana_destroy_output(out);

    out = parse_str("from, 25%, 75%, to", KatanaParserModeKeyframeKeyList);
    assert(out->keyframe_keys != nullptr && out->keyframe_keys->length == 4);
    katana_destroy_output(out);

    out = parse_str("screen and (min-width: 500px), print", KatanaParserModeMediaList);
    assert(out->medias != nullptr && out->medias->length == 2);
    katana_destroy_output(out);

    out = parse_str("1px solid rgba(10, 20, 30, 0.5)", KatanaParserModeValue);
    assert(out->values != nullptr && out->values->length == 3);
    katana_destroy_output(out);

    out = parse_str("ul > li.active + li[title~=\"hello\"]:hover", KatanaParserModeSelector);
    assert(out->selectors != nullptr && out->selectors->length == 1);
    KatanaSelector *sel = out->selectors->data[0];
    assert(katana_calc_specificity_for_selector(sel) > 0);
    katana_destroy_output(out);

    out = parse_str("color: red; font-size: 14px !important;", KatanaParserModeDeclarationList);
    assert(out->declarations != nullptr && out->declarations->length == 2);
    katana_destroy_output(out);
}

static void test_error_recovery (void) {
    const char *bad_css = "a { color: red; bad::syntax;; } p { padding: 1px; }";
    KatanaOutput *out = parse_str(bad_css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr);
    assert(out->stylesheet->rules.length >= 1);
    katana_destroy_output(out);

    out = parse_str("", KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr);
    assert(out->stylesheet->rules.length == 0);
    katana_destroy_output(out);
}

static void test_custom_properties_and_hex_alpha (void) {
    const char *css =
            ":root {\n"
            "  --accent: #3584e4cc;\n"
            "  --short: #0f8a;\n"
            "}\n"
            "window:active titlebar {\n"
            "  background: linear-gradient(to bottom, var(--accent), var(--missing, #112233));\n"
            "  border-bottom: 1px solid var(--short);\n"
            "}\n";

    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr);
    assert(out->errors.length == 0);
    assert(out->stylesheet->rules.length == 2);

    KatanaStyleRule *root_rule = out->stylesheet->rules.data[0];
    assert(root_rule->base.type == KatanaRuleStyle);
    assert(root_rule->declarations->length == 2);

    KatanaDeclaration *d0 = root_rule->declarations->data[0];
    assert(strcmp(d0->property, "--accent") == 0);
    assert(d0->raw != nullptr && strstr(d0->raw, "#3584e4cc") != nullptr);

    KatanaDeclaration *d1 = root_rule->declarations->data[1];
    assert(strcmp(d1->property, "--short") == 0);
    assert(d1->raw != nullptr && strstr(d1->raw, "#0f8a") != nullptr);

    KatanaStyleRule *tb_rule = out->stylesheet->rules.data[1];
    assert(tb_rule->declarations->length == 2);
    KatanaDeclaration *bg = tb_rule->declarations->data[0];
    assert(strcmp(bg->property, "background") == 0);
    assert(bg->raw != nullptr && strstr(bg->raw, "var(--accent)") != nullptr);

    katana_destroy_output(out);
}

static void test_is_and_where_selectors (void) {
    KatanaOutput *out = parse_str(":where(#main, .card) { color: red; }",
                                  KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);
    KatanaStyleRule *r0 = out->stylesheet->rules.data[0];
    assert(r0->selectors->length == 1);
    KatanaSelector *s0 = r0->selectors->data[0];
    assert(s0->pseudo == KatanaPseudoWhere);
    assert(s0->data != nullptr && s0->data->selectors != nullptr);
    assert(s0->data->selectors->length == 2);
    assert(katana_calc_specificity_for_selector(s0) == 0);
    katana_destroy_output(out);

    out = parse_str("button:is(.close, #primary) { color: white; }",
                    KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);
    KatanaStyleRule *r1 = out->stylesheet->rules.data[0];
    KatanaSelector *s1 = r1->selectors->data[0];
    /* button (1) + max(.close=0x100, #primary=0x10000) = 0x10001 */
    assert(katana_calc_specificity_for_selector(s1) == 0x10001);
    katana_destroy_output(out);

    /* Selectors Level 4 :not() with selector list */
    out = parse_str("button:not(.disabled, #hidden) { opacity: 1; }",
                    KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);
    KatanaStyleRule *r2 = out->stylesheet->rules.data[0];
    KatanaSelector *s2 = r2->selectors->data[0];
    assert(katana_calc_specificity_for_selector(s2) == 0x10001);
    katana_destroy_output(out);
}

static void test_empty_declarations (void) {
    const char *cases[] = {
        "foo:",
        "foo :",
        "\n/**/ foo: ",
        "foo:;",
        " /**/ foo /**/ :",
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        KatanaOutput *out = parse_str(cases[i], KatanaParserModeDeclarationList);
        assert(out->declarations != nullptr);
        assert(out->declarations->length == 1);
        KatanaDeclaration *d = out->declarations->data[0];
        assert(strcmp(d->property, "foo") == 0);
        assert(d->important == false);
        assert(d->values != nullptr && d->values->length == 0);
        assert(d->raw != nullptr && strcmp(d->raw, "") == 0);
        katana_destroy_output(out);
    }
}

static void test_important_edge_cases (void) {
    /* Comment and whitespace between '!' and 'important', mixed ASCII case */
    KatanaOutput *out = parse_str("foo: 9000  ! /**/\t IMPORTant /**/\x0c",
                                  KatanaParserModeDeclarationList);
    assert(out->declarations != nullptr && out->declarations->length == 1);
    KatanaDeclaration *d = out->declarations->data[0];
    assert(d->important == true);
    assert(d->values->length == 1);
    katana_destroy_output(out);

    /* Non-ASCII dotted capital I (U+0130) must NOT match ASCII 'important' */
    out = parse_str("foo: 9000 !\xC4\xB0mportant", KatanaParserModeDeclarationList);
    assert(out->declarations != nullptr && out->declarations->length == 1);
    d = out->declarations->data[0];
    assert(d->important == false);
    assert(d->values->length == 3);
    katana_destroy_output(out);

    /* Trailing '!' after '!important' invalidates !important flag, keeps tokens */
    out = parse_str("foo: 9000 !important!", KatanaParserModeDeclarationList);
    assert(out->declarations != nullptr && out->declarations->length == 1);
    d = out->declarations->data[0];
    assert(d->important == false);
    assert(d->values->length == 4);
    katana_destroy_output(out);

    /* Stray '!' inside declaration list does not swallow following declaration */
    out = parse_str("z:x!;a:b", KatanaParserModeDeclarationList);
    assert(out->declarations != nullptr && out->declarations->length == 2);
    KatanaDeclaration *d0 = out->declarations->data[0];
    KatanaDeclaration *d1 = out->declarations->data[1];
    assert(strcmp(d0->property, "z") == 0 && d0->important == false && d0->values->length == 2);
    assert(strcmp(d1->property, "a") == 0 && d1->important == false && d1->values->length == 1);
    katana_destroy_output(out);
}

static void test_unknown_at_rules_and_eof (void) {
    const char *cases[] = {
        "@foo",
        "@foo bar; \t/* comment */",
        " /**/ @foo bar{[(4",
        "@foo { bar",
        "@foo [ bar",
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        KatanaOutput *out = parse_str(cases[i], KatanaParserModeStylesheet);
        assert(out->stylesheet != nullptr);
        assert(out->stylesheet->rules.length == 1);
        KatanaRule *r = out->stylesheet->rules.data[0];
        assert(r->type == KatanaRuleUnknown);
        assert(r->name != nullptr && strcmp(r->name, "@foo") == 0);
        katana_destroy_output(out);

        out = parse_str(cases[i], KatanaParserModeRule);
        assert(out->rule != nullptr);
        assert(out->rule->type == KatanaRuleUnknown);
        katana_destroy_output(out);
    }

    /* Unknown at-rule followed by a normal style rule */
    KatanaOutput *out = parse_str("@custom-rule sidebar (min-width: 400px) { .a { color: red; } } .b { color: blue; }",
                                  KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 2);
    KatanaRule *r0 = out->stylesheet->rules.data[0];
    KatanaRule *r1 = out->stylesheet->rules.data[1];
    assert(r0->type == KatanaRuleUnknown && strcmp(r0->name, "@custom-rule") == 0);
    assert(r1->type == KatanaRuleStyle);
    katana_destroy_output(out);
}

static void test_qualified_rules_and_single_declaration (void) {
    /* Empty-selector qualified rule and CDO/CDC handling */
    KatanaOutput *out = parse_str(" /**/ { color: #aaa  ", KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 1);
    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->base.type == KatanaRuleStyle && sr->selectors->length == 0);
    assert(sr->declarations->length == 1);
    katana_destroy_output(out);

    out = parse_str(" <!-- --> a<!---->{", KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 1);
    katana_destroy_output(out);

    /* At-rules mixed into KatanaParserModeDeclarationList */
    out = parse_str("@import 'foo.css'; a:b; @import 'bar.css'", KatanaParserModeDeclarationList);
    assert(out->declarations != nullptr && out->declarations->length == 1);
    assert(out->stylesheet != nullptr && out->stylesheet->imports.length == 2);
    katana_destroy_output(out);

    out = parse_str("@media screen { div{;}} a:b;; @media print{div{",
                    KatanaParserModeDeclarationList);
    assert(out->declarations != nullptr && out->declarations->length == 1);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 2);
    katana_destroy_output(out);

    /* Single-declaration mode (semicolons belong to the value) */
    out = parse_str("foo:;bar:;", KatanaParserModeDeclaration);
    assert(out->declaration != nullptr);
    assert(strcmp(out->declaration->property, "foo") == 0);
    assert(out->declaration->important == false);
    assert(out->declaration->values->length == 4);
    katana_destroy_output(out);

    out = parse_str("@foo:", KatanaParserModeDeclaration);
    assert(out->declaration == nullptr);
    katana_destroy_output(out);

    /* Long CSS value (>256 bytes) must not truncate in decl->raw */
    const char *long_decl =
            "background-image: linear-gradient(135deg, "
            "#11223344 0%, #22334455 5%, #33445566 10%, #44556677 15%, "
            "#55667788 20%, #66778899 25%, #778899aa 30%, #8899aabb 35%, "
            "#99aabbcc 40%, #aabbccdd 45%, #bbccddee 50%, #ccddeeff 55%, "
            "#11223344 60%, #22334455 65%, #33445566 70%, #44556677 75%, "
            "#55667788 80%, #66778899 85%, #778899aa 90%, #8899aabb 95%, "
            "#ddeeff00 100%)";
    out = parse_str(long_decl, KatanaParserModeDeclaration);
    assert(out->declaration != nullptr);
    assert(out->declaration->raw != nullptr);
    assert(strlen(out->declaration->raw) > 256);
    assert(strstr(out->declaration->raw, "#ddeeff00") != nullptr);
    katana_destroy_output(out);
}

static void test_comments (void) {
    const char *css =
            "/* Theme: Bear2 */\n"
            "window { color: #fff ! /* priority */ important; }\n"
            "/**/\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 1);
    assert(out->comments.length == 3);

    KatanaComment *c0 = out->comments.data[0];
    KatanaComment *c1 = out->comments.data[1];
    KatanaComment *c2 = out->comments.data[2];
    assert(strcmp(c0->text, " Theme: Bear2 ") == 0);
    assert(c0->first_line == 1);
    assert(strcmp(c1->text, " priority ") == 0);
    assert(c1->first_line == 2);
    assert(strcmp(c2->text, "") == 0);
    assert(c2->first_line == 3);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    KatanaDeclaration *d = sr->declarations->data[0];
    assert(d->important == true);
    katana_destroy_output(out);
}

static void test_units_math_functions_and_api (void) {
    /* Verify vh (previously typo'd as vm), vw, vmin, ch, fr units & numeric values */
    const char *css =
            "#hero.banner {\n"
            "  height: 100vh;\n"
            "  width: min(80vw, 1200px);\n"
            "  padding: max(10vmin, 2ch);\n"
            "  grid-template-columns: 1fr clamp(1rem, 2vw, 3rem);\n"
            "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    /* Specificity is now populated automatically on KatanaSelector */
    KatanaSelector *sel = sr->selectors->data[0];
    assert(sel->specificity == 0x10100);
    assert(sel->specificity == katana_calc_specificity_for_selector(sel));

    assert(sr->declarations->length == 4);

    KatanaDeclaration *d_height = sr->declarations->data[0];
    assert(d_height->values->length == 1);
    KatanaValue *v_vh = d_height->values->data[0];
    assert(v_vh->unit == KATANA_VALUE_VH);
    assert(v_vh->fValue == 100.0);

    KatanaDeclaration *d_width = sr->declarations->data[1];
    assert(d_width->values->length == 1);
    KatanaValue *v_min = d_width->values->data[0];
    assert(v_min->unit == KATANA_VALUE_PARSER_FUNCTION);
    assert(strcmp(v_min->function->name, "min(") == 0);
    KatanaValue *v_vw = v_min->function->args->data[0];
    assert(v_vw->unit == KATANA_VALUE_VW && v_vw->fValue == 80.0);

    KatanaDeclaration *d_pad = sr->declarations->data[2];
    KatanaValue *v_max = d_pad->values->data[0];
    assert(v_max->unit == KATANA_VALUE_PARSER_FUNCTION);
    assert(strcmp(v_max->function->name, "max(") == 0);
    KatanaValue *v_vmin = v_max->function->args->data[0];
    assert(v_vmin->unit == KATANA_VALUE_VMIN && v_vmin->fValue == 10.0);
    KatanaValue *v_ch = v_max->function->args->data[2];
    assert(v_ch->unit == KATANA_VALUE_CHS && v_ch->fValue == 2.0);

    KatanaDeclaration *d_grid = sr->declarations->data[3];
    KatanaValue *v_fr = d_grid->values->data[0];
    assert(v_fr->unit == KATANA_VALUE_FR && v_fr->fValue == 1.0);

    /* Verify stream-based dump works cleanly without stdout */
    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(ftell(fp) > 0);
    fclose(fp);

    katana_destroy_output(out);
}

static void test_calc_var_raw_formatting_and_charset (void) {
    const char *css =
            "@charset \"UTF-8\";\n"
            "window:inactive titlebar {\n"
            "  font-family: \"DejaVu Sans\", sans-serif;\n"
            "  background: linear-gradient(to bottom, var(--top), var(--bottom, #112233));\n"
            "  width: calc((var(--pad) + 4px) * 2);\n"
            "  height: calc(100% - min(20px, 5vw));\n"
            "  color: rgb(255 0 128 / 0.5);\n"
            "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->encoding != nullptr && strcmp(out->stylesheet->encoding, "UTF-8") == 0);
    assert(out->stylesheet->rules.length == 1);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->declarations->length == 5);

    KatanaDeclaration *d_font = sr->declarations->data[0];
    assert(strcmp(d_font->raw, "\"DejaVu Sans\", sans-serif") == 0);

    KatanaDeclaration *d_bg = sr->declarations->data[1];
    assert(strcmp(d_bg->raw, "linear-gradient(to bottom, var(--top), var(--bottom, #112233))") == 0);

    KatanaDeclaration *d_width = sr->declarations->data[2];
    assert(strcmp(d_width->raw, "calc((var(--pad) + 4px) * 2)") == 0);

    KatanaDeclaration *d_height = sr->declarations->data[3];
    assert(strcmp(d_height->raw, "calc(100% - min(20px, 5vw))") == 0);

    KatanaDeclaration *d_color = sr->declarations->data[4];
    assert(strcmp(d_color->raw, "rgb(255 0 128 / 0.5)") == 0);

    katana_destroy_output(out);
}

static void test_file_stream_over_16kb (void) {
    FILE *fp = tmpfile();
    assert(fp != nullptr);

    constexpr size_t rule_count = 600;
    for (size_t i = 0; i < rule_count; ++i) {
        fprintf(fp, ".rule-%zu { color: #123456; margin: 10px 20px; }\n", i);
    }
    assert(ftell(fp) > 24000);
    assert(fseek(fp, 0, SEEK_SET) == 0);

    KatanaOutput *out = katana_parse_in(fp);
    fclose(fp);
    assert(out != nullptr);
    assert(out->mode == KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr);
    assert(out->errors.length == 0);
    assert(out->stylesheet->rules.length == rule_count);

    KatanaStyleRule *first = out->stylesheet->rules.data[0];
    KatanaStyleRule *last = out->stylesheet->rules.data[rule_count - 1];
    assert(first->declarations->length == 2);
    assert(last->declarations->length == 2);

    katana_destroy_output(out);
}

static void test_supports_and_lexer_state (void) {
    const char *css =
            "@supports (display: grid) and (not (float: left)) { .grid { display: grid; } }\n"
            ".not { color: red; }\n"
            "and, or { color: blue; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 3);

    KatanaRule *r_sup = out->stylesheet->rules.data[0];
    assert(r_sup->type == KatanaRuleSupports);
    assert(r_sup->name != nullptr && strcmp(r_sup->name, "supports") == 0);

    KatanaStyleRule *r_not = out->stylesheet->rules.data[1];
    assert(r_not->base.type == KatanaRuleStyle);
    KatanaSelector *s_not = r_not->selectors->data[0];
    assert(s_not->match == KatanaSelectorMatchClass);
    assert(strcmp(s_not->data->value, "not") == 0);

    KatanaStyleRule *r_logic = out->stylesheet->rules.data[2];
    assert(r_logic->selectors->length == 2);
    katana_destroy_output(out);

    /* Ensure <supports> start condition also resets cleanly on ';' after invalid @supports */
    KatanaOutput *semi = parse_str("@supports (display: grid); .not { color: green; }", KatanaParserModeStylesheet);
    assert(semi->stylesheet != nullptr);
    assert(semi->stylesheet->rules.length >= 1);
    KatanaStyleRule *recovered = semi->stylesheet->rules.data[semi->stylesheet->rules.length - 1];
    assert(recovered->base.type == KatanaRuleStyle);
    KatanaSelector *rec_sel = recovered->selectors->data[0];
    assert(strcmp(rec_sel->data->value, "not") == 0);
    katana_destroy_output(semi);
}

static void test_escaped_strings (void) {
    const char *css =
            ".a { content: \"hello \\\"world\\\"\"; }\n"
            ".b { content: \"path\\\\to\\\\file\"; }\n"
            ".c { content: \"trailing\\\\\"; color: red; }\n"
            ".d { content: 'it\\'s \\\\fine'; }\n"
            ".e { content: \"line1\\\\\\nline2\"; margin: 1px; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 5);

    KatanaStyleRule *r_a = out->stylesheet->rules.data[0];
    KatanaDeclaration *d_a = r_a->declarations->data[0];
    KatanaValue *v_a = d_a->values->data[0];
    assert(v_a->unit == KATANA_VALUE_STRING);
    assert(strcmp(v_a->string, "hello \"world\"") == 0);

    KatanaStyleRule *r_b = out->stylesheet->rules.data[1];
    KatanaDeclaration *d_b = r_b->declarations->data[0];
    KatanaValue *v_b = d_b->values->data[0];
    assert(strcmp(v_b->string, "path\\to\\file") == 0);

    KatanaStyleRule *r_c = out->stylesheet->rules.data[2];
    assert(r_c->declarations->length == 2);
    KatanaDeclaration *d_c0 = r_c->declarations->data[0];
    KatanaDeclaration *d_c1 = r_c->declarations->data[1];
    assert(strcmp(((KatanaValue *) d_c0->values->data[0])->string, "trailing\\") == 0);
    assert(strcmp(d_c1->property, "color") == 0);

    KatanaStyleRule *r_d = out->stylesheet->rules.data[3];
    KatanaDeclaration *d_d = r_d->declarations->data[0];
    assert(strcmp(((KatanaValue *) d_d->values->data[0])->string, "it's \\fine") == 0);

    KatanaStyleRule *r_e = out->stylesheet->rules.data[4];
    assert(r_e->declarations->length == 2);

    katana_destroy_output(out);
}

static void test_namespaces_and_attrib_flags (void) {
    const char *css =
            "|div { color: red; }\n"
            "*|span.foo { color: green; }\n"
            "ns|a.bar { color: blue; }\n"
            "ns|.baz { color: black; }\n"
            "div[ns|href] { color: white; }\n"
            "a[|title=\"Hello\" i] { color: yellow; }\n"
            "a[ns|data=\"Val\" s] { color: cyan; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 7);

    KatanaStyleRule *r0 = out->stylesheet->rules.data[0];
    KatanaSelector *s0 = r0->selectors->data[0];
    assert(s0->match == KatanaSelectorMatchTag);
    assert(s0->tag != nullptr && s0->tag->prefix != nullptr && strcmp(s0->tag->prefix, "") == 0);
    assert(strcmp(s0->tag->local, "div") == 0);
    assert(s0->specificity == 1);

    KatanaStyleRule *r1 = out->stylesheet->rules.data[1];
    KatanaSelector *s1 = r1->selectors->data[0];
    assert(s1->match == KatanaSelectorMatchTag);
    assert(strcmp(s1->tag->prefix, "*") == 0 && strcmp(s1->tag->local, "span") == 0);
    assert(s1->tagHistory != nullptr && s1->tagHistory->match == KatanaSelectorMatchClass);
    assert(strcmp(s1->tagHistory->data->value, "foo") == 0);
    assert(s1->specificity == 0x101);

    KatanaStyleRule *r2 = out->stylesheet->rules.data[2];
    KatanaSelector *s2 = r2->selectors->data[0];
    assert(strcmp(s2->tag->prefix, "ns") == 0 && strcmp(s2->tag->local, "a") == 0);
    assert(s2->tagHistory != nullptr && strcmp(s2->tagHistory->data->value, "bar") == 0);
    assert(s2->specificity == 0x101);

    KatanaStyleRule *r3 = out->stylesheet->rules.data[3];
    KatanaSelector *s3 = r3->selectors->data[0];
    assert(strcmp(s3->tag->prefix, "ns") == 0 && strcmp(s3->tag->local, "*") == 0);
    assert(s3->tagHistory != nullptr && strcmp(s3->tagHistory->data->value, "baz") == 0);
    assert(s3->specificity == 0x100);

    KatanaStyleRule *r4 = out->stylesheet->rules.data[4];
    KatanaSelector *s4 = r4->selectors->data[0];
    KatanaSelector *a4 = s4->tagHistory;
    assert(a4 != nullptr && a4->match == KatanaSelectorMatchAttributeSet);
    assert(a4->data->attribute != nullptr);
    assert(strcmp(a4->data->attribute->prefix, "ns") == 0);
    assert(strcmp(a4->data->attribute->local, "href") == 0);

    KatanaStyleRule *r5 = out->stylesheet->rules.data[5];
    KatanaSelector *a5 = ((KatanaSelector *) r5->selectors->data[0])->tagHistory;
    assert(a5 != nullptr && a5->match == KatanaSelectorMatchAttributeExact);
    assert(strcmp(a5->data->attribute->prefix, "") == 0);
    assert(strcmp(a5->data->attribute->local, "title") == 0);
    assert(a5->data->bits.attributeMatchType == KatanaAttributeMatchTypeCaseInsensitive);
    assert(strcmp(a5->data->value, "Hello") == 0);

    KatanaStyleRule *r6 = out->stylesheet->rules.data[6];
    KatanaSelector *a6 = ((KatanaSelector *) r6->selectors->data[0])->tagHistory;
    assert(a6 != nullptr && a6->match == KatanaSelectorMatchAttributeExact);
    assert(strcmp(a6->data->attribute->prefix, "ns") == 0);
    assert(strcmp(a6->data->attribute->local, "data") == 0);
    assert(a6->data->bits.attributeMatchType == KatanaAttributeMatchTypeCaseSensitiveExplicit);

    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(fseek(fp, 0, SEEK_SET) == 0);
    char dump[2048] = {};
    size_t n = fread(dump, 1, sizeof(dump) - 1, fp);
    dump[n] = '\0';
    fclose(fp);
    assert(strstr(dump, "|div") != nullptr);
    assert(strstr(dump, "*|span.foo") != nullptr);
    assert(strstr(dump, "ns|a.bar") != nullptr);
    assert(strstr(dump, "a[ns|data=\"Val\" s]") != nullptr);
    assert(strstr(dump, "ns|*.baz") != nullptr);
    assert(strstr(dump, "[ns|href]") != nullptr);
    assert(strstr(dump, "[|title=\"Hello\" i]") != nullptr);

    katana_destroy_output(out);

    /* Reject unsupported attribute match flag */
    KatanaOutput *bad_flag = parse_str("[a=\"b\" bogus]", KatanaParserModeSelector);
    assert(bad_flag->selectors == nullptr);
    katana_destroy_output(bad_flag);

    KatanaOutput *bad_rule = parse_str("a[b=\"c\" bogus] { color: red; }", KatanaParserModeStylesheet);
    assert(bad_rule->stylesheet != nullptr && bad_rule->stylesheet->rules.length == 0);
    katana_destroy_output(bad_rule);
}

static void test_content_pseudo_no_cycle (void) {
    const char *css = "div::content.bar { color: red; } ::content.foo { color: blue; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 2);

    KatanaStyleRule *r0 = out->stylesheet->rules.data[0];
    KatanaSelector *s0 = r0->selectors->data[0];
    size_t hops0 = 0;
    for (KatanaSelector *cur = s0; cur != nullptr; cur = cur->tagHistory) {
        ++hops0;
        assert(hops0 < 10);
    }
    assert(hops0 == 3);
    assert(s0->specificity == 0x102);
    assert(s0->specificity == katana_calc_specificity_for_selector(s0));

    KatanaStyleRule *r1 = out->stylesheet->rules.data[1];
    KatanaSelector *s1 = r1->selectors->data[0];
    size_t hops1 = 0;
    for (KatanaSelector *cur = s1; cur != nullptr; cur = cur->tagHistory) {
        ++hops1;
        assert(hops1 < 10);
    }
    assert(hops1 == 2);
    assert(s1->specificity == 0x101);

    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(ftell(fp) > 0);
    fclose(fp);

    katana_destroy_output(out);
}

static void test_keyframes_percentage_and_from_to (void) {
    const char *css =
            "@keyframes fade { from { opacity: 0; } 50% { opacity: 0.5; } to { opacity: 1; } }\n"
            "@keyframes bad { fromage { opacity: 0; } }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr);
    assert(out->stylesheet->rules.length == 2);

    KatanaKeyframesRule *kf_rule = out->stylesheet->rules.data[0];
    assert(kf_rule->base.type == KatanaRuleKeyframes);
    assert(kf_rule->keyframes->length == 3);

    KatanaKeyframe *kf_from = kf_rule->keyframes->data[0];
    KatanaValue *v_from = kf_from->selectors->data[0];
    assert(v_from->unit == KATANA_VALUE_NUMBER && v_from->fValue == 0.0);
    assert(strcmp(v_from->raw, "from") == 0);

    KatanaKeyframe *kf_mid = kf_rule->keyframes->data[1];
    KatanaValue *v_mid = kf_mid->selectors->data[0];
    assert(v_mid->unit == KATANA_VALUE_PERCENTAGE && v_mid->fValue == 50.0);
    assert(strcmp(v_mid->raw, "50%") == 0);

    KatanaKeyframe *kf_to = kf_rule->keyframes->data[2];
    KatanaValue *v_to = kf_to->selectors->data[0];
    assert(v_to->unit == KATANA_VALUE_NUMBER && v_to->fValue == 100.0);
    assert(strcmp(v_to->raw, "to") == 0);

    KatanaKeyframesRule *kf_bad = out->stylesheet->rules.data[1];
    assert(kf_bad->base.type == KatanaRuleKeyframes);
    assert(kf_bad->keyframes->length == 0);

    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(fseek(fp, 0, SEEK_SET) == 0);
    char dump[2048] = {};
    size_t n = fread(dump, 1, sizeof(dump) - 1, fp);
    dump[n] = '\0';
    fclose(fp);
    assert(strstr(dump, "from") != nullptr);
    assert(strstr(dump, "50%") != nullptr);
    assert(strstr(dump, "to") != nullptr);

    katana_destroy_output(out);
}

static void test_large_integers_and_embedded_nul (void) {
    KatanaOutput *big = parse_str("div { z-index: 9999999999; }", KatanaParserModeStylesheet);
    assert(big->stylesheet != nullptr && big->errors.length == 0);
    assert(big->stylesheet->rules.length == 1);
    KatanaStyleRule *r = big->stylesheet->rules.data[0];
    KatanaDeclaration *d = r->declarations->data[0];
    KatanaValue *v = d->values->data[0];
    assert(v->unit == KATANA_VALUE_NUMBER);
    assert(v->fValue == 9999999999.0);
    assert(strcmp(v->raw, "9999999999") == 0);
    katana_destroy_output(big);

    /* CSS Syntax 3 §3.3: NUL is replaced with U+FFFD (\xEF\xBF\xBD) during preprocessing */
    static const char with_nul[] = "a { content: \"x\0y\"; }\r\n\fb { color: blue; }";
    KatanaOutput *out = katana_parse(with_nul, sizeof(with_nul) - 1, KatanaParserModeStylesheet);
    assert(out != nullptr && out->errors.length == 0);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 2);
    KatanaStyleRule *r0 = out->stylesheet->rules.data[0];
    KatanaDeclaration *d0 = r0->declarations->data[0];
    KatanaValue *v0 = d0->values->data[0];
    assert(v0->unit == KATANA_VALUE_STRING);
    assert(strcmp(v0->string, "x\xEF\xBF\xBDy") == 0);
    KatanaStyleRule *r2 = out->stylesheet->rules.data[1];
    assert(r2->declarations->length == 1);
    KatanaDeclaration *d2 = r2->declarations->data[0];
    assert(strcmp(d2->property, "color") == 0);
    assert(strcmp(d2->raw, "blue") == 0);
    katana_destroy_output(out);
}

static void test_multiline_comment_locations (void) {
    const char *css =
            "a {}\n"
            "/* c1\n"
            "   c2 */ div /* mid1\n"
            "mid2 */ span ; { color: red; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr);
    assert(out->comments.length == 2);

    KatanaComment *c0 = out->comments.data[0];
    assert(c0->first_line == 2 && c0->first_column == 1);
    assert(c0->last_line == 3 && c0->last_column == 8);

    KatanaComment *c1 = out->comments.data[1];
    assert(c1->first_line == 3 && c1->first_column == 14);
    assert(c1->last_line == 4 && c1->last_column == 7);

    assert(out->errors.length > 0);
    KatanaError *err = out->errors.data[0];
    assert(err->first_line == 4 && err->first_column == 14);

    katana_destroy_output(out);
}

static void test_dump_edge_cases (void) {
    const char *css =
            "@media screen {\n"
            "  @font-face { src: url(a.woff2); }\n"
            "  @keyframes k { 50% { opacity: 0.5; } }\n"
            "  @supports (display: grid) { .g { display: grid; } }\n"
            "  @custom foo bar;\n"
            "  .s { color: red !important; }\n"
            "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 1);
    KatanaMediaRule *mr = out->stylesheet->rules.data[0];
    assert(mr->base.type == KatanaRuleMedia && mr->rules != nullptr && mr->rules->length == 5);

    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(fseek(fp, 0, SEEK_SET) == 0);
    char dump[2048] = {};
    size_t n = fread(dump, 1, sizeof(dump) - 1, fp);
    dump[n] = '\0';
    fclose(fp);

    assert(strstr(dump, "@font-face {") != nullptr);
    assert(strstr(dump, "@keyframes k {") != nullptr);
    assert(strstr(dump, "50% {") != nullptr);
    assert(strstr(dump, "@supports") != nullptr);
    assert(strstr(dump, "@custom") != nullptr);
    assert(strstr(dump, "  color: red !important;\n") != nullptr);
    katana_destroy_output(out);

    static const KatanaParserMode fragment_modes[] = {
        KatanaParserModeRule,
        KatanaParserModeKeyframeRule,
        KatanaParserModeKeyframeKeyList,
        KatanaParserModeMediaList,
        KatanaParserModeValue,
        KatanaParserModeSelector,
        KatanaParserModeDeclarationList,
        KatanaParserModeDeclaration,
    };
    for (size_t i = 0; i < sizeof(fragment_modes) / sizeof(fragment_modes[0]); ++i) {
        KatanaOutput *err_out = parse_str("???", fragment_modes[i]);
        FILE *tmp = tmpfile();
        assert(tmp != nullptr);
        katana_dump_output_to_file(err_out, tmp);
        fclose(tmp);
        katana_destroy_output(err_out);
    }
}

static void test_lower_bound_prefix_pseudos (void) {
    const char *css =
            "a:first, "
            "a:first-child, "
            "a::first-letter, "
            "a::first-line, "
            "a:first-of-type, "
            "a::-webkit-scrollbar, "
            "a::-webkit-scrollbar-track, "
            "a::-webkit-scrollbar-track-piece, "
            "a:host, "
            "a:nth-child(2n), "
            "a:nth-last-child(2n), "
            "a:nth-of-type(2n), "
            "a:nth-last-of-type(2n), "
            "a:lang(en), "
            "a:HOVER, "
            "a:FIRST-CHILD, "
            "a:NTH-CHILD(3n), "
            "a:first-bogus { color: red; }\n";
    static const KatanaPseudoType expected[] = {
        KatanaPseudoUnknown, /* :first is page-only outside @page */
        KatanaPseudoFirstChild,
        KatanaPseudoFirstLetter,
        KatanaPseudoFirstLine,
        KatanaPseudoFirstOfType,
        KatanaPseudoScrollbar,
        KatanaPseudoScrollbarTrack,
        KatanaPseudoScrollbarTrackPiece,
        KatanaPseudoHost,
        KatanaPseudoNthChild,
        KatanaPseudoNthLastChild,
        KatanaPseudoNthOfType,
        KatanaPseudoNthLastOfType,
        KatanaPseudoLang,
        KatanaPseudoHover,
        KatanaPseudoFirstChild,
        KatanaPseudoNthChild,
        KatanaPseudoUnknown,
    };

    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    constexpr size_t expected_count = sizeof(expected) / sizeof(expected[0]);
    assert(sr->selectors->length == expected_count);

    for (size_t i = 0; i < expected_count; ++i) {
        KatanaSelector *root = sr->selectors->data[i];
        assert(root->tagHistory != nullptr);
        assert(root->tagHistory->pseudo == expected[i]);
    }

    katana_destroy_output(out);
}

static void test_signed_dimensions_and_bare_hash (void) {
    const char *css = "div { height: -10dvh; width: +5svw; min-height: -2.5cqh; border-color: #; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->declarations->length == 4);

    KatanaDeclaration *d0 = sr->declarations->data[0];
    KatanaValue *v0 = d0->values->data[0];
    assert(v0->unit == KATANA_VALUE_DVH && v0->fValue == -10.0);
    assert(strcmp(d0->raw, "-10dvh") == 0);

    KatanaDeclaration *d1 = sr->declarations->data[1];
    KatanaValue *v1 = d1->values->data[0];
    assert(v1->unit == KATANA_VALUE_SVW && v1->fValue == 5.0);
    assert(strcmp(d1->raw, "5svw") == 0);

    KatanaDeclaration *d2 = sr->declarations->data[2];
    KatanaValue *v2 = d2->values->data[0];
    assert(v2->unit == KATANA_VALUE_CQH && v2->fValue == -2.5);
    assert(strcmp(d2->raw, "-2.5cqh") == 0);

    KatanaDeclaration *d3 = sr->declarations->data[3];
    KatanaValue *v3 = d3->values->data[0];
    assert(v3->unit == KATANA_VALUE_PARSER_HEXCOLOR);
    assert(strcmp(d3->raw, "#") == 0);

    katana_destroy_output(out);

    /* Unknown units still fall back to signed KATANA_VALUE_DIMENSION */
    KatanaOutput *unk = parse_str("div { a: -10foo; b: +5bar; }", KatanaParserModeStylesheet);
    assert(unk->stylesheet != nullptr && unk->errors.length == 0);
    KatanaStyleRule *usr = unk->stylesheet->rules.data[0];
    assert(usr->declarations->length == 2);
    KatanaDeclaration *u0 = usr->declarations->data[0];
    KatanaValue *uv0 = u0->values->data[0];
    assert(uv0->unit == KATANA_VALUE_DIMENSION && strcmp(uv0->string, "-10foo") == 0);
    KatanaDeclaration *u1 = usr->declarations->data[1];
    KatanaValue *uv1 = u1->values->data[0];
    assert(uv1->unit == KATANA_VALUE_DIMENSION && strcmp(uv1->string, "5bar") == 0);
    katana_destroy_output(unk);
}

static void test_unquoted_url_escapes_and_eof_comment (void) {
    KatanaOutput *u = parse_str("div { background: url(foo\\)bar.png); width: 50%%; }\n", KatanaParserModeStylesheet);
    assert(u->stylesheet != nullptr && u->errors.length == 0);
    assert(u->stylesheet->rules.length == 1);
    KatanaStyleRule *sr = u->stylesheet->rules.data[0];
    assert(sr->declarations->length == 2);

    KatanaDeclaration *d_bg = sr->declarations->data[0];
    KatanaValue *v_bg = d_bg->values->data[0];
    assert(v_bg->unit == KATANA_VALUE_URI && strcmp(v_bg->string, "foo)bar.png") == 0);

    KatanaDeclaration *d_w = sr->declarations->data[1];
    assert(d_w->values->length == 2);
    KatanaValue *v_w0 = d_w->values->data[0];
    KatanaValue *v_w1 = d_w->values->data[1];
    assert(v_w0->unit == KATANA_VALUE_PERCENTAGE && v_w0->fValue == 50.0);
    assert(v_w1->unit == KATANA_VALUE_UNKNOWN);
    katana_destroy_output(u);

    KatanaOutput *eof1 = parse_str("a { color: red; }\n/* unterminated comment at eof", KatanaParserModeStylesheet);
    assert(eof1->stylesheet != nullptr && eof1->errors.length == 0);
    assert(eof1->stylesheet->rules.length == 1);
    assert(eof1->comments.length == 1);
    KatanaComment *c1 = eof1->comments.data[0];
    assert(strcmp(c1->text, " unterminated comment at eof") == 0);
    katana_destroy_output(eof1);

    KatanaOutput *eof2 = parse_str("/* trailing stars***", KatanaParserModeStylesheet);
    assert(eof2->stylesheet != nullptr && eof2->errors.length == 0);
    assert(eof2->comments.length == 1);
    KatanaComment *c2 = eof2->comments.data[0];
    assert(strcmp(c2->text, " trailing stars***") == 0);
    katana_destroy_output(eof2);
}

static void test_selector_and_value_functions (void) {
    const char *css_sel = ":host(div), :host-context(.dark), :any(.a, .b), ::cue(b) { color: red; }\n";
    KatanaOutput *out = parse_str(css_sel, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->selectors->length == 4);

    KatanaSelector *s0 = sr->selectors->data[0];
    assert(s0->match == KatanaSelectorMatchPseudoClass && s0->pseudo == KatanaPseudoHost);
    assert(s0->data->selectors != nullptr && s0->data->selectors->length == 1);

    KatanaSelector *s1 = sr->selectors->data[1];
    assert(s1->match == KatanaSelectorMatchPseudoClass && s1->pseudo == KatanaPseudoHostContext);
    assert(s1->data->selectors != nullptr && s1->data->selectors->length == 1);

    KatanaSelector *s2 = sr->selectors->data[2];
    assert(s2->match == KatanaSelectorMatchPseudoClass && s2->pseudo == KatanaPseudoAny);
    assert(s2->data->selectors != nullptr && s2->data->selectors->length == 2);

    KatanaSelector *s3 = sr->selectors->data[3];
    assert(s3->match == KatanaSelectorMatchPseudoElement && s3->pseudo == KatanaPseudoCue);
    assert(s3->data->selectors != nullptr && s3->data->selectors->length == 1);

    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(fseek(fp, 0, SEEK_SET) == 0);
    char dump[1024] = {};
    size_t n = fread(dump, 1, sizeof(dump) - 1, fp);
    dump[n] = '\0';
    fclose(fp);
    assert(strstr(dump, ":host(div)") != nullptr);
    assert(strstr(dump, ":host-context(.dark)") != nullptr);
    assert(strstr(dump, ":any(.a, .b)") != nullptr);
    assert(strstr(dump, "::cue(b)") != nullptr);
    katana_destroy_output(out);

    const char *css_val =
            ".v { --a: any(1); --b: cue(2); --x: is(1); --w: where(3); "
            "--y: not(foo); --z: host(bar); --hc: host-context(baz); }\n";
    KatanaOutput *vout = parse_str(css_val, KatanaParserModeStylesheet);
    assert(vout->stylesheet != nullptr && vout->errors.length == 0);
    assert(vout->stylesheet->rules.length == 1);
    KatanaStyleRule *vr = vout->stylesheet->rules.data[0];
    assert(vr->declarations->length == 7);
    static const char *const expected_raw[] = {
        "any(1)",
        "cue(2)",
        "is(1)",
        "where(3)",
        "not(foo)",
        "host(bar)",
        "host-context(baz)",
    };
    for (size_t i = 0; i < 7; ++i) {
        KatanaDeclaration *d = vr->declarations->data[i];
        KatanaValue *v = d->values->data[0];
        assert(v->unit == KATANA_VALUE_PARSER_FUNCTION);
        assert(strcmp(d->raw, expected_raw[i]) == 0);
    }
    katana_destroy_output(vout);
}

static void test_null_api_inputs_and_ascii_folding (void) {
    assert(katana_parse(nullptr, 0, KatanaParserModeStylesheet) == nullptr);
    assert(katana_parse(nullptr, 5, KatanaParserModeRule) == nullptr);
    assert(katana_parse_string(nullptr, KatanaParserModeStylesheet) == nullptr);
    assert(katana_parse_in(nullptr) == nullptr);
    katana_dump_output_to_file(nullptr, stdout);
    katana_destroy_output(nullptr);

    const char *css =
            "@keyframes k { FROM { opacity: 0; } TO { opacity: 1 !IMPORTANT; } }\n"
            "@media ALL and (min-width: 100px) { li:FIRST-CHILD, li:NTH-CHILD(2n) { color: red; } }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 2);

    KatanaKeyframesRule *kf = out->stylesheet->rules.data[0];
    assert(kf->keyframes->length == 2);
    KatanaKeyframe *kf_from = kf->keyframes->data[0];
    KatanaKeyframe *kf_to = kf->keyframes->data[1];
    assert(strcmp(((KatanaValue *) kf_from->selectors->data[0])->raw, "from") == 0);
    assert(strcmp(((KatanaValue *) kf_to->selectors->data[0])->raw, "to") == 0);
    assert(((KatanaDeclaration *) kf_to->declarations->data[0])->important);

    KatanaMediaRule *mr = out->stylesheet->rules.data[1];
    KatanaStyleRule *sr = mr->rules->data[0];
    assert(sr->selectors->length == 2);
    KatanaSelector *s0 = sr->selectors->data[0];
    KatanaSelector *s1 = sr->selectors->data[1];
    assert(s0->tagHistory != nullptr && s0->tagHistory->pseudo == KatanaPseudoFirstChild);
    assert(s1->tagHistory != nullptr && s1->tagHistory->pseudo == KatanaPseudoNthChild);

    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(fseek(fp, 0, SEEK_SET) == 0);
    char dump[1024] = {};
    size_t n = fread(dump, 1, sizeof(dump) - 1, fp);
    dump[n] = '\0';
    fclose(fp);
    assert(strstr(dump, "@media (min-width: 100px)") != nullptr);
    katana_destroy_output(out);
}

static void test_namespace_and_scratch_reset (void) {
    FILE *fp = tmpfile();
    assert(fp != nullptr);
    fputs("@namespace url(\"http://www.w3.org/1999/xhtml\");\n", fp);
    fputs("@namespace svg \"http://www.w3.org/2000/svg\";\n", fp);
    constexpr size_t rule_count = 200;
    for (size_t i = 0; i < rule_count; ++i) {
        fprintf(fp, ".item-%zu { width: calc(100%% - %zupx + min(10px, 2vw)); background: linear-gradient(to bottom, #112233, #445566); }\n",
                i, i);
    }
    assert(fseek(fp, 0, SEEK_SET) == 0);

    KatanaOutput *out = katana_parse_in(fp);
    fclose(fp);
    assert(out != nullptr && out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == rule_count);

    KatanaStyleRule *first = out->stylesheet->rules.data[0];
    KatanaStyleRule *last = out->stylesheet->rules.data[rule_count - 1];
    assert(strcmp(((KatanaDeclaration *) first->declarations->data[0])->raw,
                  "calc(100% - 0px + min(10px, 2vw))") == 0);
    assert(strcmp(((KatanaDeclaration *) last->declarations->data[0])->raw,
                  "calc(100% - 199px + min(10px, 2vw))") == 0);
    assert(strcmp(((KatanaDeclaration *) last->declarations->data[1])->raw,
                  "linear-gradient(to bottom, #112233, #445566)") == 0);
    katana_destroy_output(out);
}

static void dump_output (const KatanaOutput *out, char *buf, size_t buf_size) {
    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(fseek(fp, 0, SEEK_SET) == 0);
    size_t n = fread(buf, 1, buf_size - 1, fp);
    buf[n] = '\0';
    fclose(fp);
}

static void test_empty_media_rules (void) {
    const char *css = "@media screen {} @media {} @media screen { @media print {} }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 3);

    KatanaMediaRule *m0 = out->stylesheet->rules.data[0];
    assert(m0->base.type == KatanaRuleMedia);
    assert(m0->medias != nullptr && m0->medias->length == 1);
    assert(m0->rules != nullptr && m0->rules->length == 0);

    KatanaMediaRule *m1 = out->stylesheet->rules.data[1];
    assert(m1->base.type == KatanaRuleMedia);
    assert(m1->medias != nullptr && m1->medias->length == 0);
    assert(m1->rules != nullptr && m1->rules->length == 0);

    KatanaMediaRule *m2 = out->stylesheet->rules.data[2];
    assert(m2->base.type == KatanaRuleMedia);
    assert(m2->rules != nullptr && m2->rules->length == 1);
    KatanaMediaRule *inner = m2->rules->data[0];
    assert(inner->base.type == KatanaRuleMedia);
    assert(inner->rules != nullptr && inner->rules->length == 0);

    char dump[1024];
    dump_output(out, dump, sizeof(dump));
    assert(strstr(dump, "@media screen {\n}") != nullptr);
    assert(strstr(dump, "@media {\n}") != nullptr);
    assert(strstr(dump, "@media  {") == nullptr);
    assert(strstr(dump, "@media print {\n}") != nullptr);
    katana_destroy_output(out);
}

static void test_string_escaping_roundtrip (void) {
    const char *css =
            "a { content: \"a\\\"b\"; }\n"
            "b { content: \"a\\\\b\"; }\n"
            "c { content: 'a\"b'; }\n"
            "d { content: 'a\\\\\"b'; }\n"
            "e[data='x\"y'] { content: \"end\\\\\"; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 5);

    static const char *const expected_raw[] = {
        "\"a\\\"b\"",
        "\"a\\\\b\"",
        "\"a\\\"b\"",
        "\"a\\\\\\\"b\"",
        "\"end\\\\\"",
    };
    for (size_t i = 0; i < 5; ++i) {
        KatanaStyleRule *sr = out->stylesheet->rules.data[i];
        assert(sr->declarations != nullptr && sr->declarations->length == 1);
        KatanaDeclaration *d = sr->declarations->data[0];
        assert(strcmp(d->raw, expected_raw[i]) == 0);
    }

    char dump[1024];
    dump_output(out, dump, sizeof(dump));
    assert(strstr(dump, "e[data=\"x\\\"y\"]") != nullptr);

    const char *body = strchr(dump, '\n');
    assert(body != nullptr);
    KatanaOutput *reparsed = parse_str(body + 1, KatanaParserModeStylesheet);
    assert(reparsed->stylesheet != nullptr && reparsed->errors.length == 0);
    assert(reparsed->stylesheet->rules.length == 5);
    for (size_t i = 0; i < 5; ++i) {
        KatanaStyleRule *orig_r = out->stylesheet->rules.data[i];
        KatanaStyleRule *new_r = reparsed->stylesheet->rules.data[i];
        KatanaDeclaration *orig_d = orig_r->declarations->data[0];
        KatanaDeclaration *new_d = new_r->declarations->data[0];
        KatanaValue *orig_v = orig_d->values->data[0];
        KatanaValue *new_v = new_d->values->data[0];
        assert(strcmp(new_d->raw, orig_d->raw) == 0);
        assert(strcmp(new_v->string, orig_v->string) == 0);
    }
    KatanaStyleRule *new_e = reparsed->stylesheet->rules.data[4];
    KatanaSelector *attr = ((KatanaSelector *) new_e->selectors->data[0])->tagHistory;
    assert(attr != nullptr && attr->match == KatanaSelectorMatchAttributeExact);
    assert(strcmp(attr->data->value, "x\"y") == 0);

    katana_destroy_output(reparsed);
    katana_destroy_output(out);
}

static void test_calc_comments_and_var_empty_fallback (void) {
    const char *calc_css =
            "div {\n"
            "  width: calc(10px /* c */ * 2);\n"
            "  height: calc(10px /* c */ / 2);\n"
            "  margin: calc(10px /* c */ );\n"
            "  padding: calc((10px /* c */ ) + 5px);\n"
            "}\n";
    KatanaOutput *calc_out = parse_str(calc_css, KatanaParserModeStylesheet);
    assert(calc_out->stylesheet != nullptr && calc_out->errors.length == 0);
    assert(calc_out->comments.length == 4);
    assert(calc_out->stylesheet->rules.length == 1);
    KatanaStyleRule *calc_r = calc_out->stylesheet->rules.data[0];
    assert(calc_r->declarations != nullptr && calc_r->declarations->length == 4);
    static const char *const expected_calc[] = {
        "calc(10px * 2)",
        "calc(10px / 2)",
        "calc(10px)",
        "calc((10px) + 5px)",
    };
    for (size_t i = 0; i < 4; ++i) {
        KatanaDeclaration *d = calc_r->declarations->data[i];
        assert(strcmp(d->raw, expected_calc[i]) == 0);
    }
    katana_destroy_output(calc_out);

    const char *var_css = "div { --a: var(--x, ); --b: var(--y,); --c: calc(10px + var(--z, )); }\n";
    KatanaOutput *var_out = parse_str(var_css, KatanaParserModeStylesheet);
    assert(var_out->stylesheet != nullptr && var_out->errors.length == 0);
    assert(var_out->stylesheet->rules.length == 1);
    KatanaStyleRule *var_r = var_out->stylesheet->rules.data[0];
    assert(var_r->declarations != nullptr && var_r->declarations->length == 3);

    KatanaDeclaration *d0 = var_r->declarations->data[0];
    KatanaValue *v0 = d0->values->data[0];
    assert(v0->unit == KATANA_VALUE_PARSER_FUNCTION && strcmp(v0->function->name, "var(") == 0);
    assert(v0->function->args != nullptr && v0->function->args->length == 2);
    KatanaValue *a0 = v0->function->args->data[0];
    KatanaValue *a1 = v0->function->args->data[1];
    assert(a0->unit == KATANA_VALUE_IDENT && strcmp(a0->string, "--x") == 0);
    assert(a1->unit == KATANA_VALUE_PARSER_OPERATOR && a1->iValue == ',');
    assert(strcmp(d0->raw, "var(--x, )") == 0);

    KatanaDeclaration *d1 = var_r->declarations->data[1];
    KatanaValue *v1 = d1->values->data[0];
    assert(v1->unit == KATANA_VALUE_PARSER_FUNCTION && v1->function->args->length == 2);
    assert(strcmp(d1->raw, "var(--y, )") == 0);

    KatanaDeclaration *d2 = var_r->declarations->data[2];
    assert(strcmp(d2->raw, "calc(10px + var(--z, ))") == 0);
    katana_destroy_output(var_out);
}

static void test_uri_and_import_quoting (void) {
    const char *css =
            "@import url(\"a b.css\") screen;\n"
            "div { background: url(\"a b.png\"); list-style: url('a\"b.png'); cursor: url(plain.cur); mask: url(foo\\)bar.png); }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->imports.length == 1);
    assert(out->stylesheet->rules.length == 1);

    KatanaImportRule *imp = out->stylesheet->imports.data[0];
    assert(strcmp(imp->href, "a b.css") == 0);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->declarations != nullptr && sr->declarations->length == 4);
    static const char *const expected_raw[] = {
        "url(\"a b.png\")",
        "url(\"a\\\"b.png\")",
        "url(plain.cur)",
        "url(\"foo)bar.png\")",
    };
    for (size_t i = 0; i < 4; ++i) {
        KatanaDeclaration *d = sr->declarations->data[i];
        assert(strcmp(d->raw, expected_raw[i]) == 0);
    }

    char dump[1024];
    dump_output(out, dump, sizeof(dump));
    assert(strstr(dump, "@import url(\"a b.css\") screen;") != nullptr);
    assert(strstr(dump, "mask: url(\"foo)bar.png\");") != nullptr);

    const char *body = strchr(dump, '\n');
    assert(body != nullptr);
    KatanaOutput *reparsed = parse_str(body + 1, KatanaParserModeStylesheet);
    assert(reparsed->stylesheet != nullptr && reparsed->errors.length == 0);
    assert(reparsed->stylesheet->imports.length == 1);
    assert(strcmp(((KatanaImportRule *) reparsed->stylesheet->imports.data[0])->href, "a b.css") == 0);
    assert(reparsed->stylesheet->rules.length == 1);
    KatanaStyleRule *rep_sr = reparsed->stylesheet->rules.data[0];
    assert(rep_sr->declarations != nullptr && rep_sr->declarations->length == 4);
    for (size_t i = 0; i < 4; ++i) {
        KatanaDeclaration *d = rep_sr->declarations->data[i];
        assert(strcmp(d->raw, expected_raw[i]) == 0);
    }

    katana_destroy_output(reparsed);
    katana_destroy_output(out);
}

static void test_uppercase_pseudo_and_media_error_dump (void) {
    KatanaParserMode bad_mode = KatanaParserModeStylesheet;
    uint8_t raw_mode = 99;
    static_assert(sizeof(bad_mode) == sizeof(raw_mode));
    memcpy(&bad_mode, &raw_mode, sizeof(bad_mode));
    assert(katana_parse("a{}", 3, bad_mode) == nullptr);

    const char *pseudo_css = "li:NTH-CHILD(2n+1), li:NTH-OF-TYPE(3), li:NTH-LAST-CHILD(-2) { color: red; }\n";
    KatanaOutput *pout = parse_str(pseudo_css, KatanaParserModeStylesheet);
    assert(pout->stylesheet != nullptr && pout->errors.length == 0);
    assert(pout->stylesheet->rules.length == 1);
    KatanaStyleRule *sr = pout->stylesheet->rules.data[0];
    assert(sr->selectors != nullptr && sr->selectors->length == 3);

    KatanaSelector *s0 = sr->selectors->data[0];
    KatanaSelector *s1 = sr->selectors->data[1];
    KatanaSelector *s2 = sr->selectors->data[2];
    assert(s0->tagHistory != nullptr && s0->tagHistory->pseudo == KatanaPseudoNthChild);
    assert(strcmp(s0->tagHistory->data->value, "nth-child(") == 0);
    assert(s1->tagHistory != nullptr && s1->tagHistory->pseudo == KatanaPseudoNthOfType);
    assert(strcmp(s1->tagHistory->data->value, "nth-of-type(") == 0);
    assert(s2->tagHistory != nullptr && s2->tagHistory->pseudo == KatanaPseudoNthLastChild);
    assert(strcmp(s2->tagHistory->data->value, "nth-last-child(") == 0);

    char pdump[1024];
    dump_output(pout, pdump, sizeof(pdump));
    assert(strstr(pdump, "li:nth-child(2n+1)") != nullptr);
    assert(strstr(pdump, "li:nth-of-type(3)") != nullptr);
    assert(strstr(pdump, "li:nth-last-child(-2)") != nullptr);
    katana_destroy_output(pout);

    KatanaOutput *mout = parse_str("@media 123 { a { color: red; } }\n", KatanaParserModeStylesheet);
    assert(mout->stylesheet != nullptr && mout->stylesheet->rules.length == 1);
    KatanaMediaRule *mr = mout->stylesheet->rules.data[0];
    assert(mr->base.type == KatanaRuleMedia && mr->medias != nullptr && mr->medias->length == 1);
    KatanaMediaQuery *mq = mr->medias->data[0];
    assert(mq->restrictor == KatanaMediaQueryRestrictorNot && mq->type == nullptr);

    char mdump[1024];
    dump_output(mout, mdump, sizeof(mdump));
    assert(strstr(mdump, "@media not all {") != nullptr);
    assert(strstr(mdump, "@media not  {") == nullptr);
    katana_destroy_output(mout);
}

static void test_locale_independent_numbers_and_scientific (void) {
    const char *sci_css =
            "div { opacity: 1e-1; width: 1.5e2px; height: 2e1%; margin: 1e2em; "
            "--d: 1e2dvh; --e: 1e; --ea: 1e-a; }\n";
    KatanaOutput *sci = parse_str(sci_css, KatanaParserModeStylesheet);
    assert(sci->stylesheet != nullptr && sci->errors.length == 0);
    assert(sci->stylesheet->rules.length == 1);
    KatanaStyleRule *sr = sci->stylesheet->rules.data[0];
    assert(sr->declarations != nullptr && sr->declarations->length == 7);

    KatanaDeclaration *d0 = sr->declarations->data[0];
    KatanaValue *v0 = d0->values->data[0];
    assert(v0->unit == KATANA_VALUE_NUMBER && v0->fValue == 0.1);
    assert(strcmp(d0->raw, "1e-1") == 0);

    KatanaDeclaration *d1 = sr->declarations->data[1];
    KatanaValue *v1 = d1->values->data[0];
    assert(v1->unit == KATANA_VALUE_PX && v1->fValue == 150.0);
    assert(strcmp(d1->raw, "1.5e2px") == 0);

    KatanaDeclaration *d2 = sr->declarations->data[2];
    KatanaValue *v2 = d2->values->data[0];
    assert(v2->unit == KATANA_VALUE_PERCENTAGE && v2->fValue == 20.0);
    assert(strcmp(d2->raw, "2e1%") == 0);

    KatanaDeclaration *d3 = sr->declarations->data[3];
    KatanaValue *v3 = d3->values->data[0];
    assert(v3->unit == KATANA_VALUE_EMS && v3->fValue == 100.0);
    assert(strcmp(d3->raw, "1e2em") == 0);

    KatanaDeclaration *d4 = sr->declarations->data[4];
    KatanaValue *v4 = d4->values->data[0];
    assert(v4->unit == KATANA_VALUE_DVH && v4->fValue == 100.0);

    KatanaDeclaration *d5 = sr->declarations->data[5];
    KatanaValue *v5 = d5->values->data[0];
    assert(v5->unit == KATANA_VALUE_DIMENSION && strcmp(v5->string, "1e") == 0);

    KatanaDeclaration *d6 = sr->declarations->data[6];
    KatanaValue *v6 = d6->values->data[0];
    assert(v6->unit == KATANA_VALUE_DIMENSION && strcmp(v6->string, "1e-a") == 0);
    katana_destroy_output(sci);

    static const char *const comma_locales[] = {
        "de_DE.UTF-8", "de_DE.utf8",
        "fr_FR.UTF-8", "fr_FR.utf8",
        "es_ES.UTF-8", "es_ES.utf8",
        "pt_BR.UTF-8", "pt_BR.utf8",
    };
    bool switched = false;
    for (size_t i = 0; i < sizeof(comma_locales) / sizeof(comma_locales[0]); ++i) {
        if (setlocale(LC_NUMERIC, comma_locales[i]) != nullptr) {
            switched = true;
            break;
        }
    }
    if (!switched) {
        fprintf(stderr, "skipping comma-decimal locale check: no comma-decimal locale installed\n");
        return;
    }

    KatanaOutput *loc = parse_str("div { opacity: 0.5; width: 1.75em; z-index: 1e2; }\n", KatanaParserModeStylesheet);
    assert(setlocale(LC_NUMERIC, "C") != nullptr);
    assert(loc->stylesheet != nullptr && loc->errors.length == 0);
    assert(loc->stylesheet->rules.length == 1);
    KatanaStyleRule *lsr = loc->stylesheet->rules.data[0];
    assert(lsr->declarations != nullptr && lsr->declarations->length == 3);
    assert(((KatanaValue *) ((KatanaDeclaration *) lsr->declarations->data[0])->values->data[0])->fValue == 0.5);
    assert(((KatanaValue *) ((KatanaDeclaration *) lsr->declarations->data[1])->values->data[0])->fValue == 1.75);
    assert(((KatanaValue *) ((KatanaDeclaration *) lsr->declarations->data[2])->values->data[0])->fValue == 100.0);
    katana_destroy_output(loc);
}

static void test_nth_lexer_scoping (void) {
    const char *css =
            "div+nav { color: red; }\n"
            "p+noscript { color: blue; }\n"
            "li:nth-child(2n+1), li:nth-last-of-type(2n - 1), li:not(tr:nth-of-type(-n+3)) { --a: 2n; --b: 10n-1; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 3);

    KatanaStyleRule *r2 = out->stylesheet->rules.data[2];
    assert(r2->declarations != nullptr && r2->declarations->length == 2);
    KatanaDeclaration *da = r2->declarations->data[0];
    KatanaDeclaration *db = r2->declarations->data[1];
    KatanaValue *va = da->values->data[0];
    KatanaValue *vb = db->values->data[0];
    assert(va->unit == KATANA_VALUE_DIMENSION && strcmp(va->string, "2n") == 0);
    assert(vb->unit == KATANA_VALUE_DIMENSION && strcmp(vb->string, "10n-1") == 0);

    char dump[1024];
    dump_output(out, dump, sizeof(dump));
    const char *body = strchr(dump, '\n');
    assert(body != nullptr);
    KatanaOutput *reparsed = parse_str(body + 1, KatanaParserModeStylesheet);
    assert(reparsed->stylesheet != nullptr && reparsed->errors.length == 0);
    assert(reparsed->stylesheet->rules.length == 3);
    katana_destroy_output(reparsed);
    katana_destroy_output(out);
}

static void test_any_unknown_and_functional_pseudos (void) {
    const char *css =
            ".x:any(.a, .b), :any(.a, .b).x, div:dir(rtl), div:foo(3), "
            "div::part(btn), div::slotted(span.active), div::view-transition-group(*) { color: red; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);

    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->selectors != nullptr && sr->selectors->length == 7);

    KatanaSelector *s0 = sr->selectors->data[0];
    assert(s0->match == KatanaSelectorMatchClass);
    assert(s0->tagHistory != nullptr && s0->tagHistory->pseudo == KatanaPseudoAny);
    assert(s0->tagHistory->data->selectors != nullptr && s0->tagHistory->data->selectors->length == 2);

    KatanaSelector *s1 = sr->selectors->data[1];
    assert(s1->pseudo == KatanaPseudoAny);
    assert(s1->tagHistory != nullptr && s1->tagHistory->match == KatanaSelectorMatchClass);

    KatanaSelector *s4 = sr->selectors->data[4];
    assert(s4->tagHistory != nullptr && s4->tagHistory->match == KatanaSelectorMatchPseudoElement);

    char dump[1024];
    dump_output(out, dump, sizeof(dump));
    assert(strstr(dump, ".x:any(.a, .b)") != nullptr);
    assert(strstr(dump, ":any(.a, .b).x") != nullptr);
    assert(strstr(dump, "div:dir(rtl)") != nullptr);
    assert(strstr(dump, "div:foo(3)") != nullptr);
    assert(strstr(dump, "div::part(btn)") != nullptr);
    assert(strstr(dump, "div::slotted(span.active)") != nullptr);
    assert(strstr(dump, "div::view-transition-group(*)") != nullptr);
    katana_destroy_output(out);
}

static void test_specificity_pseudo_elements_host_and_saturation (void) {
    const char *css =
            "div::before, div.foo, ::cue(b), div::part(btn), "
            ":host, :host(#id.cls), :host-context(.dark), :any(#a, .b) { color: red; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->selectors != nullptr && sr->selectors->length == 8);

    static const unsigned expected_sp[8] = {
        0x2,     /* div::before */
        0x101,   /* div.foo */
        0x1,     /* ::cue(b) */
        0x2,     /* div::part(btn) */
        0x100,   /* :host */
        0x10200, /* :host(#id.cls) */
        0x200,   /* :host-context(.dark) */
        0x10000, /* :any(#a, .b) */
    };
    for (size_t i = 0; i < 8; ++i) {
        KatanaSelector *sel = sr->selectors->data[i];
        assert(sel->specificity == expected_sp[i]);
        assert(sel->specificity == katana_calc_specificity_for_selector(sel));
    }
    katana_destroy_output(out);

    char buf[1024];
    size_t pos = (size_t) snprintf(buf, sizeof(buf), ":is(#id.cls span)");
    for (size_t i = 0; i < 255; ++i) {
        pos += (size_t) snprintf(buf + pos, sizeof(buf) - pos, " a");
    }
    snprintf(buf + pos, sizeof(buf) - pos, " { color: red; }");

    KatanaOutput *sat = parse_str(buf, KatanaParserModeStylesheet);
    assert(sat->stylesheet != nullptr && sat->errors.length == 0);
    assert(sat->stylesheet->rules.length == 1);
    KatanaStyleRule *ssr = sat->stylesheet->rules.data[0];
    KatanaSelector *ssel = ssr->selectors->data[0];
    assert(ssel->specificity == 0x101ff);
    katana_destroy_output(sat);
}

static void test_page_keyframes_list_bang_calc_mq4_and_fragment_cols (void) {
    KatanaOutput *p = parse_str("@page { margin: 1cm; } a { color: red; }\n", KatanaParserModeStylesheet);
    assert(p->stylesheet != nullptr);
    assert(p->stylesheet->rules.length == 2);
    KatanaRule *p0 = p->stylesheet->rules.data[0];
    assert(p0->type == KatanaRulePage && strcmp(p0->name, "page") == 0);
    KatanaPageRule *pr = (KatanaPageRule *) p0;
    assert(pr->declarations != nullptr && pr->declarations->length == 1);
    katana_destroy_output(p);

    KatanaOutput *kf = parse_str("@keyframes \"my anim\" { from { opacity: 0; } to { opacity: 1; } }\n",
                                 KatanaParserModeStylesheet);
    assert(kf->stylesheet != nullptr && kf->errors.length == 0);
    char kfdump[512];
    dump_output(kf, kfdump, sizeof(kfdump));
    assert(strstr(kfdump, "@keyframes \"my anim\" {") != nullptr);
    const char *kfbody = strchr(kfdump, '\n');
    assert(kfbody != nullptr);
    KatanaOutput *kf2 = parse_str(kfbody + 1, KatanaParserModeStylesheet);
    assert(kf2->stylesheet != nullptr && kf2->errors.length == 0 && kf2->stylesheet->rules.length == 1);
    katana_destroy_output(kf2);
    katana_destroy_output(kf);

    const char *decl_css =
            "div {\n"
            "  grid: (a b) 1fr;\n"
            "  --empty: () 1fr;\n"
            "  color: red !important fail;\n"
            "  width: calc(-(10px));\n"
            "  height: calc(2 * -(10px + 5px));\n"
            "  margin: calc(10px - -(5px));\n"
            "}\n";
    KatanaOutput *dc = parse_str(decl_css, KatanaParserModeStylesheet);
    assert(dc->stylesheet != nullptr && dc->errors.length == 0);
    assert(dc->stylesheet->rules.length == 1);
    KatanaStyleRule *dsr = dc->stylesheet->rules.data[0];
    assert(dsr->declarations != nullptr && dsr->declarations->length == 6);
    static const char *const expected_decls[] = {
        "(a b) 1fr",
        "() 1fr",
        "red !important fail",
        "calc(-(10px))",
        "calc(2 * -(10px + 5px))",
        "calc(10px - -(5px))",
    };
    for (size_t i = 0; i < 6; ++i) {
        KatanaDeclaration *d = dsr->declarations->data[i];
        assert(strcmp(d->raw, expected_decls[i]) == 0);
    }
    katana_destroy_output(dc);

    const char *mq_css =
            "@media not (min-width: 600px) { a { color: red; } }\n"
            "@media not (min-width: 600px) and (color) { b { color: blue; } }\n";
    KatanaOutput *mq = parse_str(mq_css, KatanaParserModeStylesheet);
    assert(mq->stylesheet != nullptr && mq->errors.length == 0);
    assert(mq->stylesheet->rules.length == 2);
    char mqdump[1024];
    dump_output(mq, mqdump, sizeof(mqdump));
    assert(strstr(mqdump, "@media not (min-width: 600px) {") != nullptr);
    assert(strstr(mqdump, "@media not all and (min-width: 600px) and (color) {") != nullptr);
    const char *mqbody = strchr(mqdump, '\n');
    assert(mqbody != nullptr);
    KatanaOutput *mq2 = parse_str(mqbody + 1, KatanaParserModeStylesheet);
    assert(mq2->stylesheet != nullptr && mq2->errors.length == 0 && mq2->stylesheet->rules.length == 2);
    katana_destroy_output(mq2);
    katana_destroy_output(mq);

    KatanaOutput *f1 = parse_str("/* c1 */ .a", KatanaParserModeSelector);
    assert(f1->errors.length == 0 && f1->comments.length == 1);
    KatanaComment *c1 = f1->comments.data[0];
    assert(c1->first_line == 1 && c1->first_column == 1);
    assert(c1->last_line == 1 && c1->last_column == 8);
    katana_destroy_output(f1);

    KatanaOutput *f2 = parse_str("  /* c2 */ color: red;", KatanaParserModeDeclarationList);
    assert(f2->errors.length == 0 && f2->comments.length == 1);
    KatanaComment *c2 = f2->comments.data[0];
    assert(c2->first_line == 1 && c2->first_column == 3);
    assert(c2->last_line == 1 && c2->last_column == 10);
    katana_destroy_output(f2);

    KatanaOutput *f3 = parse_str("\n/* c3 */ a { color: red; }", KatanaParserModeRule);
    assert(f3->errors.length == 0 && f3->comments.length == 1);
    KatanaComment *c3 = f3->comments.data[0];
    assert(c3->first_line == 2 && c3->first_column == 1);
    assert(c3->last_line == 2 && c3->last_column == 8);
    katana_destroy_output(f3);

    KatanaOutput *f4 = parse_str("..a", KatanaParserModeSelector);
    assert(f4->errors.length > 0);
    KatanaError *e4 = f4->errors.data[0];
    assert(e4->first_line == 1 && e4->first_column == 2);
    katana_destroy_output(f4);
}

static char *dump_to_string (KatanaOutput *out) {
    FILE *fp = tmpfile();
    assert(fp != nullptr);
    katana_dump_output_to_file(out, fp);
    assert(fseek(fp, 0, SEEK_END) == 0);
    long sz = ftell(fp);
    assert(sz >= 0);
    assert(fseek(fp, 0, SEEK_SET) == 0);
    char *buf = malloc((size_t) sz + 1);
    assert(buf != nullptr);
    size_t n = sz > 0 ? fread(buf, 1, (size_t) sz, fp) : 0;
    buf[n] = '\0';
    fclose(fp);
    return buf;
}

static void test_layer_and_supports_ast (void) {
    const char *css =
        "@layer a, b.c;\n"
        "@layer theme { a { color: red; } }\n"
        "@layer { b { color: blue; } }\n"
        "@layer outer { @layer inner { c { display: block; } } }\n"
        "@supports (display: grid) and selector(a:has(> img)) { .g { display: grid; } }\n"
        "@supports (not (display: foo)) or (color: red) { .x { color: red; } }\n"
        "@supports not (display: foo) { .y { color: green; } }\n";

    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->errors.length == 0);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 7);

    KatanaLayerRule *l0 = out->stylesheet->rules.data[0];
    assert(l0->base.type == KatanaRuleLayer);
    assert(l0->names != nullptr && l0->names->length == 2);
    assert(strcmp(l0->names->data[0], "a") == 0);
    assert(strcmp(l0->names->data[1], "b.c") == 0);
    assert(l0->rules == nullptr);

    KatanaLayerRule *l1 = out->stylesheet->rules.data[1];
    assert(l1->base.type == KatanaRuleLayer);
    assert(l1->names != nullptr && l1->names->length == 1);
    assert(strcmp(l1->names->data[0], "theme") == 0);
    assert(l1->rules != nullptr && l1->rules->length == 1);

    KatanaLayerRule *l2 = out->stylesheet->rules.data[2];
    assert(l2->base.type == KatanaRuleLayer);
    assert(l2->names != nullptr && l2->names->length == 0);
    assert(l2->rules != nullptr && l2->rules->length == 1);

    KatanaLayerRule *l3 = out->stylesheet->rules.data[3];
    assert(l3->base.type == KatanaRuleLayer && l3->rules != nullptr && l3->rules->length == 1);
    KatanaLayerRule *l3_in = l3->rules->data[0];
    assert(l3_in->base.type == KatanaRuleLayer && l3_in->names->length == 1);
    assert(strcmp(l3_in->names->data[0], "inner") == 0);
    assert(l3_in->rules != nullptr && l3_in->rules->length == 1);

    KatanaSupportsRule *s0 = out->stylesheet->rules.data[4];
    assert(s0->base.type == KatanaRuleSupports);
    assert(s0->condition != nullptr);
    assert(strstr(s0->condition, "selector(a:has(> img))") != nullptr);
    assert(s0->rules != nullptr && s0->rules->length == 1);

    KatanaSupportsRule *s1 = out->stylesheet->rules.data[5];
    assert(s1->base.type == KatanaRuleSupports && s1->condition != nullptr);
    assert(strstr(s1->condition, "(not (display: foo)) or (color: red)") != nullptr);
    assert(s1->rules != nullptr && s1->rules->length == 1);

    KatanaSupportsRule *s2 = out->stylesheet->rules.data[6];
    assert(s2->base.type == KatanaRuleSupports && s2->condition != nullptr);
    assert(strcmp(s2->condition, "not (display: foo)") == 0);
    assert(s2->rules != nullptr && s2->rules->length == 1);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "@layer a, b.c;") != nullptr);
    assert(strstr(dumped, "@layer theme {") != nullptr);
    assert(strstr(dumped, "@supports (display: grid) and selector(a:has(> img)) {") != nullptr);
    free(dumped);

    katana_destroy_output(out);
}

static void test_mq4_ranges_or_and_parens (void) {
    const char *css =
        "@media (width >= 600px) { a { color: red; } }\n"
        "@media (400px <= width <= 800px) { a { color: red; } }\n"
        "@media (600px < width) { a { color: red; } }\n"
        "@media ((min-width: 400px) or (orientation: landscape)) { a { color: red; } }\n"
        "@media screen and ((width >= 600px) or (hover: hover)) { a { color: red; } }\n"
        "@media (not (color)) { a { color: red; } }\n"
        "@media not (prefers-color-scheme: dark) { a { color: red; } }\n";

    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->errors.length == 0);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 7);

    KatanaMediaRule *m0 = out->stylesheet->rules.data[0];
    KatanaMediaQuery *q0 = m0->medias->data[0];
    assert(q0->expressions->length == 1);
    KatanaMediaQueryExp *e0 = q0->expressions->data[0];
    assert(e0->is_range && strcmp(e0->feature, "width") == 0);
    assert(strcmp(e0->raw, "width >= 600px") == 0);
    assert(e0->values->length == 1);

    KatanaMediaRule *m1 = out->stylesheet->rules.data[1];
    KatanaMediaQueryExp *e1 = ((KatanaMediaQuery *) m1->medias->data[0])->expressions->data[0];
    assert(e1->is_range && strcmp(e1->feature, "width") == 0);
    assert(strcmp(e1->raw, "400px <= width <= 800px") == 0);
    assert(e1->values->length == 2);

    KatanaMediaRule *m4 = out->stylesheet->rules.data[4];
    KatanaMediaQuery *q4 = m4->medias->data[0];
    assert(q4->type != nullptr && strcmp(q4->type, "screen") == 0);
    assert(q4->expressions->length == 1);
    KatanaMediaQueryExp *e4 = q4->expressions->data[0];
    assert(e4->is_range && strstr(e4->raw, " or ") != nullptr);

    KatanaMediaRule *m5 = out->stylesheet->rules.data[5];
    KatanaMediaQueryExp *e5 = ((KatanaMediaQuery *) m5->medias->data[0])->expressions->data[0];
    assert(e5->is_range && strcmp(e5->raw, "not (color)") == 0);

    KatanaMediaRule *m6 = out->stylesheet->rules.data[6];
    KatanaMediaQuery *q6 = m6->medias->data[0];
    assert(q6->restrictor == KatanaMediaQueryRestrictorNot && q6->expressions->length == 1);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "@media (width >= 600px)") != nullptr);
    assert(strstr(dumped, "@media (400px <= width <= 800px)") != nullptr);
    assert(strstr(dumped, "((width >= 600px) or (hover: hover))") != nullptr);
    free(dumped);

    katana_destroy_output(out);
}

static void test_selectors4_has_nth_of_and_nesting_amp (void) {
    KatanaOutput *out = parse_str(
        "div:has(> img, + p) {}\n"
        "li:nth-child(2n+1 of .item.active) {}\n"
        "li:nth-last-child(odd of li#main) {}\n"
        "& {}\n"
        "&:hover {}\n"
        ".dark & {}\n",
        KatanaParserModeStylesheet);
    assert(out->errors.length == 0);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 6);

    KatanaStyleRule *r0 = out->stylesheet->rules.data[0];
    KatanaSelector *s0 = r0->selectors->data[0];
    assert(s0->match == KatanaSelectorMatchTag && s0->tagHistory != nullptr);
    assert(s0->tagHistory->pseudo == KatanaPseudoHas);
    assert(s0->tagHistory->data->selectors != nullptr && s0->tagHistory->data->selectors->length == 2);
    assert(s0->specificity == 2u);

    KatanaStyleRule *r1 = out->stylesheet->rules.data[1];
    KatanaSelector *s1 = r1->selectors->data[0];
    assert(s1->match == KatanaSelectorMatchTag && s1->tagHistory != nullptr);
    assert(s1->tagHistory->pseudo == KatanaPseudoNthChild);
    assert(strcmp(s1->tagHistory->data->argument, "2n+1") == 0);
    assert(s1->tagHistory->data->selectors != nullptr && s1->tagHistory->data->selectors->length == 1);
    assert(s1->specificity == 0x301u);

    KatanaStyleRule *r2 = out->stylesheet->rules.data[2];
    KatanaSelector *s2 = r2->selectors->data[0];
    assert(s2->match == KatanaSelectorMatchTag && s2->tagHistory != nullptr);
    assert(s2->tagHistory->pseudo == KatanaPseudoNthLastChild);
    assert(strcmp(s2->tagHistory->data->argument, "odd") == 0);
    assert(s2->tagHistory->data->selectors != nullptr && s2->tagHistory->data->selectors->length == 1);
    assert(s2->specificity == 0x10102u);

    KatanaStyleRule *r3 = out->stylesheet->rules.data[3];
    KatanaSelector *s3 = r3->selectors->data[0];
    assert(s3->match == KatanaSelectorMatchNesting);
    assert(s3->specificity == 0u);

    KatanaStyleRule *r4 = out->stylesheet->rules.data[4];
    KatanaSelector *s4 = r4->selectors->data[0];
    assert(s4->specificity == 0x100u);

    KatanaStyleRule *r5 = out->stylesheet->rules.data[5];
    KatanaSelector *s5 = r5->selectors->data[0];
    assert(s5->match == KatanaSelectorMatchNesting);
    assert(s5->specificity == 0x100u);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "div:has(> img, + p)") != nullptr);
    assert(strstr(dumped, "li:nth-child(2n+1 of .item.active)") != nullptr);
    assert(strstr(dumped, "li:nth-last-child(odd of li#main)") != nullptr);
    assert(strstr(dumped, "& {") != nullptr);
    assert(strstr(dumped, ".dark &") != nullptr);
    free(dumped);

    katana_destroy_output(out);
}

static void test_css_nesting (void) {
    const char *css =
        ".card {\n"
        "  color: red;\n"
        "  &:hover { color: blue; }\n"
        "  padding: 4px;\n"
        "  > .title { font-weight: bold; }\n"
        "  .meta span { color: gray; }\n"
        "  @media (prefers-color-scheme: dark) {\n"
        "    & { color: white; }\n"
        "    & > a { color: cyan; }\n"
        "  }\n"
        "  @supports (display: grid) {\n"
        "    & { display: grid; }\n"
        "  }\n"
        "}\n"
        ".a { width: 1px; & > .b { width: 2px; &:hover { width: 3px; } height: 2px; } margin: 0; }\n"
        "@font-face { font-family: 'F'; src: url(f.woff2); }\n"
        "@keyframes spin { from { opacity: 0; } to { opacity: 1; } }\n";

    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->errors.length == 0);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 4);

    KatanaStyleRule *card = out->stylesheet->rules.data[0];
    assert(card->declarations->length == 2);
    assert(strcmp(((KatanaDeclaration *) card->declarations->data[0])->property, "color") == 0);
    assert(strcmp(((KatanaDeclaration *) card->declarations->data[1])->property, "padding") == 0);
    assert(card->rules != nullptr && card->rules->length == 5);

    KatanaStyleRule *n_hover = card->rules->data[0];
    assert(n_hover->base.type == KatanaRuleStyle && n_hover->declarations->length == 1);
    KatanaStyleRule *n_title = card->rules->data[1];
    assert(n_title->base.type == KatanaRuleStyle && n_title->declarations->length == 1);
    KatanaStyleRule *n_span = card->rules->data[2];
    assert(n_span->base.type == KatanaRuleStyle && n_span->declarations->length == 1);
    KatanaMediaRule *n_med = card->rules->data[3];
    assert(n_med->base.type == KatanaRuleMedia && n_med->rules->length == 2);
    KatanaSupportsRule *n_sup = card->rules->data[4];
    assert(n_sup->base.type == KatanaRuleSupports && n_sup->rules->length == 1);

    KatanaStyleRule *a = out->stylesheet->rules.data[1];
    assert(a->declarations->length == 2);
    assert(a->rules->length == 1);
    KatanaStyleRule *b = a->rules->data[0];
    assert(b->declarations->length == 2);
    assert(b->rules->length == 1);
    KatanaStyleRule *bh = b->rules->data[0];
    assert(bh->declarations->length == 1);

    KatanaFontFaceRule *ff = out->stylesheet->rules.data[2];
    assert(ff->base.type == KatanaRuleFontFace && ff->declarations->length == 2);

    KatanaKeyframesRule *kf = out->stylesheet->rules.data[3];
    assert(kf->base.type == KatanaRuleKeyframes && kf->keyframes->length == 2);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "&:hover") != nullptr);
    assert(strstr(dumped, "> .title") != nullptr);
    assert(strstr(dumped, ".meta span") != nullptr);
    free(dumped);

    katana_destroy_output(out);

    /* Error recovery inside nested rule must not leak or corrupt outer decls */
    KatanaOutput *err_out = parse_str(
        ".wrap { color: red; &:hover { ;;; } margin: 2px; }",
        KatanaParserModeStylesheet);
    assert(err_out->stylesheet != nullptr && err_out->stylesheet->rules.length == 1);
    KatanaStyleRule *wrap = err_out->stylesheet->rules.data[0];
    assert(wrap->declarations->length == 2);
    katana_destroy_output(err_out);
}

static void test_values4_units_math_and_grid_brackets (void) {
    static const struct {
        const char *text;
        KatanaValueUnit unit;
        double val;
    } unit_cases[] = {
        { "1svw", KATANA_VALUE_SVW, 1.0 },
        { "2svh", KATANA_VALUE_SVH, 2.0 },
        { "3svi", KATANA_VALUE_SVI, 3.0 },
        { "4svb", KATANA_VALUE_SVB, 4.0 },
        { "5svmin", KATANA_VALUE_SVMIN, 5.0 },
        { "6svmax", KATANA_VALUE_SVMAX, 6.0 },
        { "7lvw", KATANA_VALUE_LVW, 7.0 },
        { "8lvh", KATANA_VALUE_LVH, 8.0 },
        { "9lvi", KATANA_VALUE_LVI, 9.0 },
        { "10lvb", KATANA_VALUE_LVB, 10.0 },
        { "11lvmin", KATANA_VALUE_LVMIN, 11.0 },
        { "12lvmax", KATANA_VALUE_LVMAX, 12.0 },
        { "13dvw", KATANA_VALUE_DVW, 13.0 },
        { "14dvh", KATANA_VALUE_DVH, 14.0 },
        { "15dvi", KATANA_VALUE_DVI, 15.0 },
        { "16dvb", KATANA_VALUE_DVB, 16.0 },
        { "17dvmin", KATANA_VALUE_DVMIN, 17.0 },
        { "18dvmax", KATANA_VALUE_DVMAX, 18.0 },
        { "19vi", KATANA_VALUE_VI, 19.0 },
        { "20vb", KATANA_VALUE_VB, 20.0 },
        { "21cqw", KATANA_VALUE_CQW, 21.0 },
        { "22cqh", KATANA_VALUE_CQH, 22.0 },
        { "23cqi", KATANA_VALUE_CQI, 23.0 },
        { "24cqb", KATANA_VALUE_CQB, 24.0 },
        { "25cqmin", KATANA_VALUE_CQMIN, 25.0 },
        { "26cqmax", KATANA_VALUE_CQMAX, 26.0 },
        { "27lh", KATANA_VALUE_LH, 27.0 },
        { "28rlh", KATANA_VALUE_RLH, 28.0 },
        { "29cap", KATANA_VALUE_CAP, 29.0 },
        { "30rcap", KATANA_VALUE_RCAP, 30.0 },
        { "31ic", KATANA_VALUE_IC, 31.0 },
        { "32ric", KATANA_VALUE_RIC, 32.0 },
        { "33rex", KATANA_VALUE_REX, 33.0 },
        { "34rch", KATANA_VALUE_RCH, 34.0 },
        { "35q", KATANA_VALUE_Q, 35.0 },
        { "2x", KATANA_VALUE_DPPX, 2.0 },
    };

    for (size_t i = 0; i < sizeof(unit_cases) / sizeof(unit_cases[0]); ++i) {
        KatanaOutput *out = parse_str(unit_cases[i].text, KatanaParserModeValue);
        assert(out->errors.length == 0);
        assert(out->values != nullptr && out->values->length == 1);
        KatanaValue *v = out->values->data[0];
        assert(v->unit == unit_cases[i].unit);
        assert(v->fValue == unit_cases[i].val);
        katana_destroy_output(out);
    }

    const char *css =
        ".math {\n"
        "  width: clamp(1rem, 2cqw + 10px, 50svw);\n"
        "  height: min(100dvh, max(20lh, 30rlh));\n"
        "  margin-top: round(nearest, 12px, 4px);\n"
        "  margin-right: mod(18px, 5px);\n"
        "  margin-bottom: rem(-18px, 5px);\n"
        "  margin-left: abs(-12px);\n"
        "  z-index: sign(-5);\n"
        "  rotate: calc(sin(45deg) * 1turn + cos(0rad) * 10deg + tan(0.5rad) * 1deg);\n"
        "  scale: asin(0.5);\n"
        "  opacity: acos(0.5);\n"
        "  line-height: atan(1);\n"
        "  font-size: atan2(10px, 20px);\n"
        "  flex-grow: pow(2, 3);\n"
        "  flex-shrink: sqrt(16);\n"
        "  order: hypot(3, 4);\n"
        "  tab-size: log(8, 2);\n"
        "  orphans: exp(1);\n"
        "  --const: calc(pi + e + infinity + -infinity + NaN);\n"
        "  grid-template-columns: [full-start] 1fr [content-start content-end] minmax(0, 2fr) [] [full-end];\n"
        "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);
    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->declarations != nullptr && sr->declarations->length == 19);

    KatanaDeclaration *grid = sr->declarations->data[18];
    assert(strcmp(grid->property, "grid-template-columns") == 0);
    assert(grid->values != nullptr && grid->values->length >= 5);
    KatanaValue *b0 = grid->values->data[0];
    assert(b0->unit == KATANA_VALUE_PARSER_BRACKET_LIST && b0->list != nullptr && b0->list->length == 1);
    KatanaValue *b1 = grid->values->data[2];
    assert(b1->unit == KATANA_VALUE_PARSER_BRACKET_LIST && b1->list != nullptr && b1->list->length == 2);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "clamp(1rem, 2cqw + 10px, 50svw)") != nullptr);
    assert(strstr(dumped, "round(nearest, 12px, 4px)") != nullptr);
    assert(strstr(dumped, "calc(pi + e + infinity + -infinity + NaN)") != nullptr);
    assert(strstr(dumped, "[full-start] 1fr [content-start content-end]") != nullptr);
    free(dumped);
    katana_destroy_output(out);
}

static void test_import_layer_supports_and_namespaces (void) {
    const char *css =
        "@import \"reset.css\" layer;\n"
        "@import url(\"theme.css\") layer(framework.base) supports(display: grid) screen and (width >= 600px);\n"
        "@import \"cond.css\" supports((display: grid) and selector(:has(*)));\n"
        "@import \"font.css\" supports(font-tech(color-COLRv1)) print;\n"
        "@import \"fmt.css\" supports(font-format(\"woff2\"));\n"
        "@namespace url(\"http://www.w3.org/1999/xhtml\");\n"
        "@namespace svg \"http://www.w3.org/2000/svg\";\n"
        "svg|a { color: green; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->imports.length == 5);
    assert(out->stylesheet->namespaces.length == 2);
    assert(out->stylesheet->rules.length == 1);

    KatanaImportRule *i0 = out->stylesheet->imports.data[0];
    assert(i0->base.type == KatanaRuleImport);
    assert(i0->layer != nullptr && strcmp(i0->layer, "") == 0);
    assert(i0->supports == nullptr);

    KatanaImportRule *i1 = out->stylesheet->imports.data[1];
    assert(i1->layer != nullptr && strcmp(i1->layer, "framework.base") == 0);
    assert(i1->supports != nullptr && strcmp(i1->supports, "display: grid") == 0);
    assert(i1->medias != nullptr && i1->medias->length == 1);

    KatanaImportRule *i2 = out->stylesheet->imports.data[2];
    assert(i2->supports != nullptr && strstr(i2->supports, "selector(:has(*))") != nullptr);

    KatanaImportRule *i3 = out->stylesheet->imports.data[3];
    assert(i3->supports != nullptr && strcmp(i3->supports, "font-tech(color-COLRv1)") == 0);

    KatanaImportRule *i4 = out->stylesheet->imports.data[4];
    assert(i4->supports != nullptr && strcmp(i4->supports, "font-format(\"woff2\")") == 0);

    KatanaNamespaceRule *ns0 = out->stylesheet->namespaces.data[0];
    assert(ns0->base.type == KatanaRuleNamespace);
    assert(ns0->prefix == nullptr);
    assert(strcmp(ns0->uri, "http://www.w3.org/1999/xhtml") == 0);

    KatanaNamespaceRule *ns1 = out->stylesheet->namespaces.data[1];
    assert(ns1->prefix != nullptr && strcmp(ns1->prefix, "svg") == 0);
    assert(strcmp(ns1->uri, "http://www.w3.org/2000/svg") == 0);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "layer;") != nullptr);
    assert(strstr(dumped, "layer(framework.base) supports(display: grid)") != nullptr);
    assert(strstr(dumped, "@namespace url(http://www.w3.org/1999/xhtml);") != nullptr);
    assert(strstr(dumped, "@namespace svg url(http://www.w3.org/2000/svg);") != nullptr);

    const char *body = strchr(dumped, '\n');
    assert(body != nullptr);
    KatanaOutput *re = parse_str(body + 1, KatanaParserModeStylesheet);
    assert(re->stylesheet != nullptr && re->errors.length == 0);
    assert(re->stylesheet->imports.length == 5);
    assert(re->stylesheet->namespaces.length == 2);
    katana_destroy_output(re);
    free(dumped);
    katana_destroy_output(out);
}

static void test_container_scope_property_and_starting_style (void) {
    const char *css =
        "@container sidebar (width >= 400px) and style(--theme: dark) { .item { color: white; } }\n"
        "@container not (height < 200px) { .short { display: none; } }\n"
        "@scope (.card) to (> .nested) { .title { font-weight: bold; } }\n"
        "@scope { p { color: black; } }\n"
        "@property --accent { syntax: \"<color>\"; inherits: false; initial-value: #336699; }\n"
        "@starting-style { .dialog { opacity: 0; } }\n"
        "@supports font-tech(color-COLRv1) and font-format(\"woff2\") { .colr { display: block; } }\n"
        "@media (aspect-ratio >= 16 / 9) and (width >= min(600px, 50vw)) { body { margin: 0; } }\n"
        ".nested {\n"
        "  @media (width >= 500px) { color: red; }\n"
        "  @supports (display: grid) { display: grid; }\n"
        "  @layer components { padding: 8px; }\n"
        "  @container (width > 300px) { gap: 4px; }\n"
        "  @scope (.inner) { margin: 2px; }\n"
        "  @starting-style { opacity: 0; }\n"
        "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 9);

    KatanaContainerRule *c0 = out->stylesheet->rules.data[0];
    assert(c0->base.type == KatanaRuleContainer);
    assert(c0->name != nullptr && strcmp(c0->name, "sidebar") == 0);
    assert(strstr(c0->condition, "style(--theme: dark)") != nullptr);
    assert(c0->rules != nullptr && c0->rules->length == 1);

    KatanaContainerRule *c1 = out->stylesheet->rules.data[1];
    assert(c1->base.type == KatanaRuleContainer && c1->name == nullptr);

    KatanaScopeRule *sc0 = out->stylesheet->rules.data[2];
    assert(sc0->base.type == KatanaRuleScope);
    assert(sc0->root != nullptr && sc0->root->length == 1);
    assert(sc0->limit != nullptr && sc0->limit->length == 1);

    KatanaScopeRule *sc1 = out->stylesheet->rules.data[3];
    assert(sc1->base.type == KatanaRuleScope && sc1->root == nullptr && sc1->limit == nullptr);

    KatanaPropertyRule *pr = out->stylesheet->rules.data[4];
    assert(pr->base.type == KatanaRuleProperty && strcmp(pr->name, "--accent") == 0);
    assert(pr->declarations != nullptr && pr->declarations->length == 3);

    KatanaStartingStyleRule *st = out->stylesheet->rules.data[5];
    assert(st->base.type == KatanaRuleStartingStyle && st->rules != nullptr && st->rules->length == 1);

    KatanaSupportsRule *sup = out->stylesheet->rules.data[6];
    assert(sup->base.type == KatanaRuleSupports);
    assert(strstr(sup->condition, "font-tech(color-COLRv1)") != nullptr);
    assert(strstr(sup->condition, "font-format(\"woff2\")") != nullptr);

    KatanaMediaRule *mr = out->stylesheet->rules.data[7];
    assert(mr->base.type == KatanaRuleMedia);

    KatanaStyleRule *nr = out->stylesheet->rules.data[8];
    assert(nr->base.type == KatanaRuleStyle && nr->rules != nullptr && nr->rules->length == 6);
    KatanaMediaRule *nm = nr->rules->data[0];
    assert(nm->base.type == KatanaRuleMedia && nm->declarations != nullptr && nm->declarations->length == 1);
    KatanaSupportsRule *nsup = nr->rules->data[1];
    assert(nsup->base.type == KatanaRuleSupports && nsup->declarations != nullptr && nsup->declarations->length == 1);
    KatanaLayerRule *nlay = nr->rules->data[2];
    assert(nlay->base.type == KatanaRuleLayer && nlay->declarations != nullptr && nlay->declarations->length == 1);
    KatanaContainerRule *nc = nr->rules->data[3];
    assert(nc->base.type == KatanaRuleContainer && nc->declarations != nullptr && nc->declarations->length == 1);
    KatanaScopeRule *nsc = nr->rules->data[4];
    assert(nsc->base.type == KatanaRuleScope && nsc->declarations != nullptr && nsc->declarations->length == 1);
    KatanaStartingStyleRule *nst = nr->rules->data[5];
    assert(nst->base.type == KatanaRuleStartingStyle && nst->declarations != nullptr && nst->declarations->length == 1);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "@container sidebar") != nullptr);
    assert(strstr(dumped, "@scope (.card) to (> .nested)") != nullptr);
    assert(strstr(dumped, "@property --accent") != nullptr);
    assert(strstr(dumped, "@starting-style {") != nullptr);
    assert(strstr(dumped, "aspect-ratio >= 16 / 9") != nullptr);
    free(dumped);
    katana_destroy_output(out);
}

static void test_page_counter_position_view_transition_and_fonts (void) {
    const char *css =
        "@page :first, chapter:left {\n"
        "  size: A4;\n"
        "  @top-center { content: \"Title\"; }\n"
        "  margin: 2cm;\n"
        "  @bottom-right { content: counter(page); }\n"
        "}\n"
        "@counter-style thumbs { system: cyclic; symbols: \"+\"; suffix: \" \"; }\n"
        "@position-try --flip { top: anchor(bottom); left: anchor(left); }\n"
        "@view-transition { navigation: auto; }\n"
        "@font-palette-values --pal { font-family: \"Bungee\"; base-palette: 1; }\n"
        "@font-feature-values \"Font One\", Bar Bell {\n"
        "  @styleset { nice-style: 12; }\n"
        "  @swash { fancy: 1; }\n"
        "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 6);

    KatanaPageRule *pg = out->stylesheet->rules.data[0];
    assert(pg->base.type == KatanaRulePage);
    assert(pg->selector != nullptr && strcmp(pg->selector, ":first, chapter:left") == 0);
    assert(pg->declarations != nullptr && pg->declarations->length == 2);
    assert(pg->margin_rules != nullptr && pg->margin_rules->length == 2);
    KatanaPageMarginRule *pm0 = pg->margin_rules->data[0];
    assert(pm0->base.type == KatanaRulePageMargin && strcmp(pm0->base.name, "@top-center") == 0);

    KatanaCounterStyleRule *cs = out->stylesheet->rules.data[1];
    assert(cs->base.type == KatanaRuleCounterStyle && strcmp(cs->name, "thumbs") == 0);
    assert(cs->declarations != nullptr && cs->declarations->length == 3);

    KatanaPositionTryRule *pt = out->stylesheet->rules.data[2];
    assert(pt->base.type == KatanaRulePositionTry && strcmp(pt->name, "--flip") == 0);
    assert(pt->declarations != nullptr && pt->declarations->length == 2);

    KatanaViewTransitionRule *vt = out->stylesheet->rules.data[3];
    assert(vt->base.type == KatanaRuleViewTransition);
    assert(vt->declarations != nullptr && vt->declarations->length == 1);

    KatanaFontPaletteValuesRule *fpv = out->stylesheet->rules.data[4];
    assert(fpv->base.type == KatanaRuleFontPaletteValues && strcmp(fpv->name, "--pal") == 0);
    assert(fpv->declarations != nullptr && fpv->declarations->length == 2);

    KatanaFontFeatureValuesRule *ffv = out->stylesheet->rules.data[5];
    assert(ffv->base.type == KatanaRuleFontFeatureValues);
    assert(ffv->families != nullptr && ffv->families->length == 2);
    assert(strcmp(ffv->families->data[0], "\"Font One\"") == 0);
    assert(strcmp(ffv->families->data[1], "Bar Bell") == 0);
    assert(ffv->rules != nullptr && ffv->rules->length == 2);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "@page :first, chapter:left") != nullptr);
    assert(strstr(dumped, "@top-center {") != nullptr);
    assert(strstr(dumped, "@counter-style thumbs {") != nullptr);
    assert(strstr(dumped, "@position-try --flip {") != nullptr);
    assert(strstr(dumped, "@view-transition {") != nullptr);
    assert(strstr(dumped, "@font-palette-values --pal {") != nullptr);
    assert(strstr(dumped, "@font-feature-values \"Font One\", Bar Bell {") != nullptr);
    free(dumped);
    katana_destroy_output(out);
}

static void test_selectors4_pseudos_lang_forgiving_and_supports_nth (void) {
    static const struct {
        const char *sel;
        KatanaPseudoType pseudo;
    } pseudo_cases[] = {
        { ":focus-visible", KatanaPseudoFocusVisible },
        { ":focus-within", KatanaPseudoFocusWithin },
        { ":placeholder-shown", KatanaPseudoPlaceholderShown },
        { ":user-valid", KatanaPseudoUserValid },
        { ":user-invalid", KatanaPseudoUserInvalid },
        { ":modal", KatanaPseudoModal },
        { ":popover-open", KatanaPseudoPopoverOpen },
        { ":fullscreen", KatanaPseudoFullScreen },
        { ":autofill", KatanaPseudoAutofill },
        { ":any-link", KatanaPseudoAnyLink },
        { ":defined", KatanaPseudoDefined },
        { ":blank", KatanaPseudoBlank },
        { ":local-link", KatanaPseudoLocalLink },
        { ":target-within", KatanaPseudoTargetWithin },
        { ":current", KatanaPseudoCurrent },
        { ":playing", KatanaPseudoPlaying },
        { ":paused", KatanaPseudoPaused },
        { ":muted", KatanaPseudoMuted },
        { ":buffering", KatanaPseudoBuffering },
        { ":stalled", KatanaPseudoStalled },
        { ":open", KatanaPseudoOpen },
        { ":closed", KatanaPseudoClosed },
        { ":dir(rtl)", KatanaPseudoDir },
        { ":state(checked)", KatanaPseudoState },
        { "::placeholder", KatanaPseudoPlaceholder },
        { "::marker", KatanaPseudoMarker },
        { "::file-selector-button", KatanaPseudoFileSelectorButton },
        { "::target-text", KatanaPseudoTargetText },
        { "::part(btn primary)", KatanaPseudoPart },
        { "::slotted(.a)", KatanaPseudoSlotted },
        { "::highlight(hl)", KatanaPseudoHighlight },
        { "::view-transition", KatanaPseudoViewTransition },
        { "::view-transition-group(root)", KatanaPseudoViewTransitionGroup },
        { "::view-transition-image-pair(root)", KatanaPseudoViewTransitionImagePair },
        { "::view-transition-old(root)", KatanaPseudoViewTransitionOld },
        { "::view-transition-new(root)", KatanaPseudoViewTransitionNew },
    };

    for (size_t i = 0; i < sizeof(pseudo_cases) / sizeof(pseudo_cases[0]); ++i) {
        KatanaOutput *out = parse_str(pseudo_cases[i].sel, KatanaParserModeSelector);
        assert(out->errors.length == 0);
        assert(out->selectors != nullptr && out->selectors->length == 1);
        KatanaSelector *s = out->selectors->data[0];
        assert(s->pseudo == pseudo_cases[i].pseudo);
        if (pseudo_cases[i].pseudo == KatanaPseudoSlotted) {
            assert(katana_calc_specificity_for_selector(s) == 0x101);
        }
        katana_destroy_output(out);
    }

    KatanaOutput *lang = parse_str("p:lang(\"en-US\", fr) { color: navy; }", KatanaParserModeStylesheet);
    assert(lang->errors.length == 0 && lang->stylesheet->rules.length == 1);
    KatanaStyleRule *lsr = lang->stylesheet->rules.data[0];
    KatanaSelector *lsel = lsr->selectors->data[0];
    assert(lsel->tagHistory != nullptr);
    assert(lsel->tagHistory->pseudo == KatanaPseudoLang);
    assert(strcmp(lsel->tagHistory->data->argument, "\"en-US\", fr") == 0);
    katana_destroy_output(lang);

    KatanaOutput *sup = parse_str("@supports selector(:nth-child(2n+1 of .a)) { a { color: red; } }",
                                  KatanaParserModeStylesheet);
    assert(sup->errors.length == 0 && sup->stylesheet->rules.length == 1);
    KatanaSupportsRule *sr = sup->stylesheet->rules.data[0];
    assert(strstr(sr->condition, ":nth-child(2n+1 of .a)") != nullptr);
    katana_destroy_output(sup);

    /* :is() and :where() are forgiving; :has() is unforgiving per CSSWG resolution */
    KatanaOutput *forg = parse_str(
        ":is(.a, ..bad, .b) {} :where(..bad, #id) {} :has(> .ok, + .alt) {} :is() {}",
        KatanaParserModeStylesheet);
    assert(forg->stylesheet != nullptr && forg->stylesheet->rules.length == 4);
    KatanaStyleRule *f0 = forg->stylesheet->rules.data[0];
    KatanaSelector *s0 = f0->selectors->data[0];
    assert(s0->pseudo == KatanaPseudoIs && s0->data->selectors->length == 2);
    KatanaStyleRule *f1 = forg->stylesheet->rules.data[1];
    KatanaSelector *s1 = f1->selectors->data[0];
    assert(s1->pseudo == KatanaPseudoWhere && s1->data->selectors->length == 1);
    assert(katana_calc_specificity_for_selector(s1) == 0);
    KatanaStyleRule *f2 = forg->stylesheet->rules.data[2];
    KatanaSelector *s2 = f2->selectors->data[0];
    assert(s2->pseudo == KatanaPseudoHas && s2->data->selectors->length == 2);
    KatanaStyleRule *f3 = forg->stylesheet->rules.data[3];
    KatanaSelector *s3 = f3->selectors->data[0];
    assert(s3->pseudo == KatanaPseudoIs && s3->data->selectors->length == 0);
    katana_destroy_output(forg);

    KatanaOutput *unforg_has = parse_str(":has(> .ok, ..bad) { color: red; }", KatanaParserModeStylesheet);
    assert(unforg_has->stylesheet != nullptr && unforg_has->stylesheet->rules.length == 0);
    assert(unforg_has->errors.length > 0);
    katana_destroy_output(unforg_has);
}

static void test_custom_property_declaration_values (void) {
    const char *css =
        ".custom {\n"
        "  --empty: ;\n"
        "  --imp: foo !important;\n"
        "  --ops: + - * / > ~ . & = :;\n"
        "  --blocks: [a b] (1 + 2) { color: red; margin: 0; };\n"
        "  color: var(--imp, #fff);\n"
        "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);
    KatanaStyleRule *sr = out->stylesheet->rules.data[0];
    assert(sr->declarations != nullptr && sr->declarations->length == 5);
    KatanaDeclaration *d0 = sr->declarations->data[0];
    assert(strcmp(d0->property, "--empty") == 0 && d0->values->length == 0);
    KatanaDeclaration *d1 = sr->declarations->data[1];
    assert(strcmp(d1->property, "--imp") == 0 && d1->important);
    KatanaDeclaration *d3 = sr->declarations->data[3];
    assert(strcmp(d3->property, "--blocks") == 0 && d3->values->length == 3);
    katana_destroy_output(out);
}

static void test_syntax3_escapes_preprocessing_bad_tokens_and_var_fallback (void) {
    /* Hex escape decoding (ASCII, UTF-8, surrogate/0/out-of-range -> U+FFFD, escaped newline) */
    const char *esc_css =
        ".\\31 a\\:b { content: \"\\41 \\000042\\1F600 \\0 \\D800 \\110000 line1\\\nline2\"; }\n"
        "p { content: \"unclosed at eof";
    KatanaOutput *out = parse_str(esc_css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 2);
    KatanaStyleRule *r0 = out->stylesheet->rules.data[0];
    KatanaSelector *s0 = r0->selectors->data[0];
    assert(s0->match == KatanaSelectorMatchClass && strcmp(s0->data->value, "1a:b") == 0);
    KatanaDeclaration *d0 = r0->declarations->data[0];
    KatanaValue *v0 = d0->values->data[0];
    assert(v0->unit == KATANA_VALUE_STRING);
    assert(strcmp(v0->string, "AB\xF0\x9F\x98\x80\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBDline1line2") == 0);
    KatanaStyleRule *r1 = out->stylesheet->rules.data[1];
    KatanaDeclaration *d1 = r1->declarations->data[0];
    KatanaValue *v1 = d1->values->data[0];
    assert(v1->unit == KATANA_VALUE_STRING && strcmp(v1->string, "unclosed at eof") == 0);
    katana_destroy_output(out);

    /* Bad-string (newline inside string) and bad-url (space in unquoted url) must fail declaration */
    KatanaOutput *bad = parse_str(
        "a { content: \"unclosed\n; color: green; background: url(foo bar); margin: 1px; }",
        KatanaParserModeStylesheet);
    assert(bad->stylesheet != nullptr && bad->stylesheet->rules.length == 1);
    assert(bad->errors.length > 0);
    KatanaStyleRule *br = bad->stylesheet->rules.data[0];
    assert(br->declarations != nullptr && br->declarations->length == 2);
    assert(strcmp(((KatanaDeclaration *) br->declarations->data[0])->property, "color") == 0);
    assert(strcmp(((KatanaDeclaration *) br->declarations->data[1])->property, "margin") == 0);
    katana_destroy_output(bad);

    /* var() arbitrary balanced fallback tokens */
    KatanaOutput *vf = parse_str(
        ".v { --a: var(--x, 1px + 2px); --b: var(--y, [a b] { color: red; }); width: calc(var(--w, 10px) + 5px); }",
        KatanaParserModeStylesheet);
    assert(vf->stylesheet != nullptr && vf->errors.length == 0);
    assert(vf->stylesheet->rules.length == 1);
    KatanaStyleRule *vsr = vf->stylesheet->rules.data[0];
    assert(vsr->declarations != nullptr && vsr->declarations->length == 3);
    katana_destroy_output(vf);
}

static void test_nesting_bare_type_selectors_and_general_enclosed (void) {
    /* Bare type selectors inside nested rules: span {}, a:hover {}, div > p {}, h1, h2 {} */
    const char *nest_css =
        ".card {\n"
        "  color: black;\n"
        "  span { font-weight: bold; }\n"
        "  a:hover { color: blue; }\n"
        "  div > p, h1, h2 { margin: 0; }\n"
        "  a:not([href=\"{\"]) { text-decoration: none; }\n"
        "  background: white;\n"
        "}\n";
    KatanaOutput *out = parse_str(nest_css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);
    KatanaStyleRule *card = out->stylesheet->rules.data[0];
    assert(card->declarations != nullptr && card->declarations->length == 2);
    assert(card->rules != nullptr && card->rules->length == 4);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "span {") != nullptr);
    assert(strstr(dumped, "a:hover {") != nullptr);
    assert(strstr(dumped, "div > p,\nh1,\nh2 {") != nullptr);
    free(dumped);
    katana_destroy_output(out);

    /* <general-enclosed> in @supports, @media, @container (including scroll-state()) */
    const char *ge_css =
        "@supports unknown-fn(1 + 2) or (display: grid) { .a { display: grid; } }\n"
        "@media foo(bar) or (min-width: 600px) { .b { color: red; } }\n"
        "@container scroll-state(stuck: top) { .c { box-shadow: none; } }\n";
    KatanaOutput *ge = parse_str(ge_css, KatanaParserModeStylesheet);
    assert(ge->stylesheet != nullptr && ge->errors.length == 0);
    assert(ge->stylesheet->rules.length == 3);
    KatanaSupportsRule *gsup = ge->stylesheet->rules.data[0];
    assert(strstr(gsup->condition, "unknown-fn(") != nullptr);
    KatanaContainerRule *gcon = ge->stylesheet->rules.data[2];
    assert(strstr(gcon->condition, "scroll-state(") != nullptr);
    katana_destroy_output(ge);
}

static void test_container_lists_ordering_column_combinator_and_modern_drafts (void) {
    /* Comma-separated @container queries + @import supports(selector(:nth-child(2n+1 of .a))) */
    const char *css =
        "@layer base, theme;\n"
        "@import \"a.css\" supports(selector(:nth-child(2n+1 of .a)));\n"
        "@namespace svg \"http://www.w3.org/2000/svg\";\n"
        "@container a (width > 100px), b (height > 100px) { .x { color: red; } }\n"
        "@import \"late.css\";\n"
        "@namespace late \"http://example.com/late\";\n"
        "col.sel || td { background: yellow; }\n"
        "@keyframes reveal { entry 0% { opacity: 0; } cover 100% { opacity: 1; } }\n"
        ".modern {\n"
        "  height: calc-size(auto, size + 10px);\n"
        "  background-image: url(\"a.png\" cross-origin(anonymous));\n"
        "  color: if(style(--theme: dark): #111; media(width >= 600px): #222; else: #fff);\n"
        "}\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    /* @import after rules and @namespace after non-namespace rules are ignored in stylesheet mode */
    assert(out->stylesheet->imports.length == 1);
    assert(out->stylesheet->namespaces.length == 1);
    assert(out->stylesheet->rules.length == 5);

    KatanaImportRule *imp = out->stylesheet->imports.data[0];
    assert(imp->supports != nullptr && strstr(imp->supports, ":nth-child(2n+1 of .a)") != nullptr);

    KatanaContainerRule *cr = out->stylesheet->rules.data[1];
    assert(cr->base.type == KatanaRuleContainer && cr->name == nullptr);
    assert(strstr(cr->condition, "a (width > 100px), b (height > 100px)") != nullptr);

    KatanaStyleRule *col = out->stylesheet->rules.data[2];
    KatanaSelector *csel = col->selectors->data[0];
    assert(csel->relation == KatanaSelectorRelationColumn);

    KatanaKeyframesRule *kf = out->stylesheet->rules.data[3];
    assert(kf->base.type == KatanaRuleKeyframes && kf->keyframes->length == 2);

    KatanaStyleRule *mod = out->stylesheet->rules.data[4];
    assert(mod->declarations != nullptr && mod->declarations->length == 3);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, "col.sel || td") != nullptr);
    assert(strstr(dumped, "entry 0%") != nullptr);
    assert(strstr(dumped, "cover 100%") != nullptr);
    assert(strstr(dumped, "calc-size(auto, size + 10px)") != nullptr);
    free(dumped);
    katana_destroy_output(out);
}

static void test_cssom_ident_escaping_bom_and_nth_ab (void) {
    /* #1: CSSOM §2.1 identifier escaping & lossless round-trip */
    const char *css =
        ".\\31 a\\:b#\\32 x\\.y[data\\:k=\"v\"] { --t: -\\31 z \\-; animation-name: \\39 foo\\:bar; }\n";
    KatanaOutput *out = parse_str(css, KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->errors.length == 0);
    assert(out->stylesheet->rules.length == 1);

    char *dumped = dump_to_string(out);
    assert(dumped != nullptr);
    assert(strstr(dumped, ".\\31 a\\:b") != nullptr);
    assert(strstr(dumped, "#\\32 x\\.y") != nullptr);
    assert(strstr(dumped, "[data\\:k=\"v\"]") != nullptr);
    assert(strstr(dumped, "-\\31 z \\-") != nullptr);
    assert(strstr(dumped, "\\39 foo\\:bar") != nullptr);

    const char *body = strchr(dumped, '\n');
    assert(body != nullptr);
    KatanaOutput *re = parse_str(body + 1, KatanaParserModeStylesheet);
    assert(re->stylesheet != nullptr && re->errors.length == 0);
    assert(re->stylesheet->rules.length == 1);
    KatanaStyleRule *rsr = re->stylesheet->rules.data[0];
    KatanaSelector *rsel = rsr->selectors->data[0];
    assert(rsel->match == KatanaSelectorMatchClass && strcmp(rsel->data->value, "1a:b") == 0);
    assert(rsel->tagHistory != nullptr && strcmp(rsel->tagHistory->data->value, "2x.y") == 0);
    KatanaDeclaration *rd1 = rsr->declarations->data[1];
    KatanaValue *rv1 = rd1->values->data[0];
    assert(rv1->unit == KATANA_VALUE_IDENT && strcmp(rv1->string, "9foo:bar") == 0);
    katana_destroy_output(re);
    free(dumped);
    katana_destroy_output(out);

    /* #2: UTF-8 BOM stripping in stylesheet and fragment modes */
    const char *bom_sheet = "\xEF\xBB\xBF@charset \"UTF-8\"; .ok { color: green; }";
    KatanaOutput *b1 = parse_str(bom_sheet, KatanaParserModeStylesheet);
    assert(b1->stylesheet != nullptr && b1->errors.length == 0);
    assert(b1->stylesheet->encoding != nullptr && strcmp(b1->stylesheet->encoding, "UTF-8") == 0);
    assert(b1->stylesheet->rules.length == 1);
    katana_destroy_output(b1);

    const char *bom_sel = "\xEF\xBB\xBF.bom-sel";
    KatanaOutput *b2 = parse_str(bom_sel, KatanaParserModeSelector);
    assert(b2->errors.length == 0 && b2->selectors != nullptr && b2->selectors->length == 1);
    KatanaSelector *bs = b2->selectors->data[0];
    assert(bs->match == KatanaSelectorMatchClass && strcmp(bs->data->value, "bom-sel") == 0);
    katana_destroy_output(b2);

    /* #4: An+B parsed into KatanaSelectorRareData.bits.nth.{a, b} */
    static const struct {
        const char *sel;
        int a;
        int b;
    } nth_cases[] = {
        { ":nth-child(odd)", 2, 1 },
        { ":nth-child(even)", 2, 0 },
        { ":nth-child(5)", 0, 5 },
        { ":nth-child(-2)", 0, -2 },
        { ":nth-child(n)", 1, 0 },
        { ":nth-child(-n+3)", -1, 3 },
        { ":nth-child(2n + 1)", 2, 1 },
        { ":nth-last-child(3n - 4 of .a)", 3, -4 },
        { ":nth-of-type(+4n)", 4, 0 },
        { ":nth-last-of-type(-3n-1)", -3, -1 },
    };
    for (size_t i = 0; i < sizeof(nth_cases) / sizeof(nth_cases[0]); ++i) {
        KatanaOutput *no = parse_str(nth_cases[i].sel, KatanaParserModeSelector);
        assert(no->errors.length == 0 && no->selectors != nullptr && no->selectors->length == 1);
        KatanaSelector *ns = no->selectors->data[0];
        assert(ns->data->bits.nth.a == nth_cases[i].a);
        assert(ns->data->bits.nth.b == nth_cases[i].b);
        katana_destroy_output(no);
    }
}

typedef struct TestNode {
    const char *tag;
    const char *id;
    const char *classes;
    const char *attrs[4][2];
    const char *pseudos[4];
    struct TestNode *parent;
    struct TestNode *prev;
    struct TestNode *next;
    struct TestNode *first_child;
} TestNode;

static const char *tn_get_tag (const void *n, [[maybe_unused]] void *ud) {
    return ((const TestNode *) n)->tag;
}

static const char *tn_get_attr (const void *n, const char *name, [[maybe_unused]] void *ud) {
    const TestNode *tn = n;
    if (strcmp(name, "id") == 0)
        return tn->id;
    if (strcmp(name, "class") == 0)
        return tn->classes;
    for (size_t i = 0; i < 4; ++i) {
        if (tn->attrs[i][0] != nullptr && strcmp(tn->attrs[i][0], name) == 0)
            return tn->attrs[i][1];
    }
    return nullptr;
}

static bool tn_has_pseudo (const void *n, [[maybe_unused]] KatanaPseudoType pt,
                           const char *name, [[maybe_unused]] const char *arg,
                           [[maybe_unused]] void *ud) {
    const TestNode *tn = n;
    if (name == nullptr)
        return false;
    for (size_t i = 0; i < 4; ++i) {
        if (tn->pseudos[i] != nullptr && strcmp(tn->pseudos[i], name) == 0)
            return true;
    }
    return false;
}

static const void *tn_get_parent (const void *n, [[maybe_unused]] void *ud) {
    return ((const TestNode *) n)->parent;
}

static const void *tn_get_prev (const void *n, [[maybe_unused]] void *ud) {
    return ((const TestNode *) n)->prev;
}

static const void *tn_get_next (const void *n, [[maybe_unused]] void *ud) {
    return ((const TestNode *) n)->next;
}

static const void *tn_get_first_child (const void *n, [[maybe_unused]] void *ud) {
    return ((const TestNode *) n)->first_child;
}

typedef struct {
    const KatanaSelector *parent_sel;
    const KatanaMatchCallbacks *cb;
} NestCtx;

static bool tn_match_nesting (const void *n, unsigned *out_sp, void *ud) {
    const NestCtx *ctx = ud;
    return katana_match_selector(ctx->parent_sel, n, ctx->cb, nullptr, out_sp);
}

typedef struct {
    const void *nodes[4];
    size_t count;
    size_t limit;
} TestCollectCtx;

static bool tn_collect_visitor (const void *n, [[maybe_unused]] unsigned sp, void *vd) {
    TestCollectCtx *c = vd;
    c->nodes[c->count++] = n;
    return c->count < c->limit;
}

static bool match_sel_str (const char *sel_str, const TestNode *node,
                           const KatanaMatchCallbacks *cb, void *ud, unsigned *out_sp) {
    KatanaOutput *out = parse_str(sel_str, KatanaParserModeSelector);
    assert(out->errors.length == 0 && out->selectors != nullptr);
    bool res = katana_match_selector_list(out->selectors, node, cb, ud, out_sp);
    katana_destroy_output(out);
    return res;
}

static void test_selector_matcher (void) {
    /* Tree:
     * <div id="app" class="root main" data-lang="en-US" data-tags="alpha beta" data-url="https://example.org/a.css">
     *   <header class="item"><span class="badge"></span></header>
     *   <p class="item active" data-empty=""></p>
     *   <section class="item"></section>
     *   <footer class="end"></footer>
     * </div>
     */
    TestNode root = {
        .tag = "div",
        .id = "app",
        .classes = "root main",
        .attrs = {
            { "data-lang", "en-US" },
            { "data-tags", "alpha beta" },
            { "data-url", "https://example.org/a.css" },
        },
        .pseudos = { "active" },
    };
    TestNode header = { .tag = "header", .classes = "item", .parent = &root };
    TestNode badge = { .tag = "span", .classes = "badge", .parent = &header };
    TestNode para = {
        .tag = "p",
        .classes = "item active",
        .attrs = { { "data-empty", "" } },
        .pseudos = { "hover" },
        .parent = &root,
    };
    TestNode section = { .tag = "section", .classes = "item", .parent = &root };
    TestNode footer = { .tag = "footer", .classes = "end", .parent = &root };

    root.first_child = &header;
    header.first_child = &badge;
    header.next = &para;
    para.prev = &header;
    para.next = &section;
    section.prev = &para;
    section.next = &footer;
    footer.prev = &section;

    const KatanaMatchCallbacks cb = {
        .get_tag = tn_get_tag,
        .get_attribute = tn_get_attr,
        .has_pseudo = tn_has_pseudo,
        .get_parent = tn_get_parent,
        .get_prev_sibling = tn_get_prev,
        .get_next_sibling = tn_get_next,
        .get_first_child = tn_get_first_child,
    };

    /* Basic tag, universal, id, class (via get_attribute fallback), case-insensitivity */
    assert(match_sel_str("DIV#app.root.main", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("*", &badge, &cb, nullptr, nullptr));
    assert(!match_sel_str(".root.missing", &root, &cb, nullptr, nullptr));

    KatanaMatchCallbacks cs_cb = cb;
    cs_cb.case_sensitive_tags = true;
    assert(!match_sel_str("DIV", &root, &cs_cb, nullptr, nullptr));
    assert(match_sel_str("div", &root, &cs_cb, nullptr, nullptr));

    /* All 7 attribute selectors + case-insensitive flag + empty value edge cases */
    assert(match_sel_str("[data-lang]", &root, &cb, nullptr, nullptr));
    assert(!match_sel_str("[data-missing]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-lang=\"en-US\"]", &root, &cb, nullptr, nullptr));
    assert(!match_sel_str("[data-lang=\"en-us\"]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-lang=\"en-us\" i]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-lang|=\"en\"]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-tags~=\"beta\"]", &root, &cb, nullptr, nullptr));
    assert(!match_sel_str("[data-tags~=\"bet\"]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-url^=\"https://\"]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-url$=\".css\"]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-url*=\"EXAMPLE\" i]", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("[data-empty=\"\"]", &para, &cb, nullptr, nullptr));
    assert(!match_sel_str("[data-empty*=\"\"]", &para, &cb, nullptr, nullptr));

    /* All 4 combinators: descendant, child, direct adjacent, indirect adjacent */
    assert(match_sel_str("div span.badge", &badge, &cb, nullptr, nullptr));
    assert(match_sel_str("header > span.badge", &badge, &cb, nullptr, nullptr));
    assert(!match_sel_str("div > span.badge", &badge, &cb, nullptr, nullptr));
    assert(match_sel_str("header + p.active", &para, &cb, nullptr, nullptr));
    assert(!match_sel_str("header + section", &section, &cb, nullptr, nullptr));
    assert(match_sel_str("header ~ footer.end", &footer, &cb, nullptr, nullptr));

    /* Structural pseudo-classes & An+B (including `of S`) */
    assert(match_sel_str(":root", &root, &cb, nullptr, nullptr));
    assert(!match_sel_str(":root", &header, &cb, nullptr, nullptr));
    assert(match_sel_str(":empty", &para, &cb, nullptr, nullptr));
    assert(!match_sel_str(":empty", &header, &cb, nullptr, nullptr));
    assert(match_sel_str(":first-child", &header, &cb, nullptr, nullptr));
    assert(match_sel_str(":last-child", &footer, &cb, nullptr, nullptr));
    assert(match_sel_str(":only-child", &badge, &cb, nullptr, nullptr));
    assert(match_sel_str(":first-of-type", &para, &cb, nullptr, nullptr));
    assert(match_sel_str(":only-of-type", &para, &cb, nullptr, nullptr));
    assert(match_sel_str(":nth-child(2)", &para, &cb, nullptr, nullptr));
    assert(match_sel_str(":nth-child(2n+1)", &section, &cb, nullptr, nullptr));
    assert(match_sel_str(":nth-child(even of .item)", &para, &cb, nullptr, nullptr));
    assert(!match_sel_str(":nth-child(even of .item)", &section, &cb, nullptr, nullptr));
    assert(match_sel_str(":nth-last-child(1)", &footer, &cb, nullptr, nullptr));
    assert(match_sel_str(":nth-last-child(1 of .item)", &section, &cb, nullptr, nullptr));

    /* Logical pseudo-classes: :is(), :where(), :not(), :has(), and dynamic :hover */
    unsigned sp_is = 0, sp_where = 0;
    assert(match_sel_str(":is(p, #app)", &para, &cb, nullptr, &sp_is));
    assert(match_sel_str(":where(p, #app)", &para, &cb, nullptr, &sp_where));
    assert(sp_is > sp_where && sp_where == 0);
    assert(match_sel_str("p:hover:not(.end)", &para, &cb, nullptr, nullptr));
    assert(!match_sel_str("p:not(.active)", &para, &cb, nullptr, nullptr));

    /* :has() with descendant, child, + and ~ relative selectors */
    assert(match_sel_str("div:has(.badge)", &root, &cb, nullptr, nullptr));
    assert(!match_sel_str("div:has(> .badge)", &root, &cb, nullptr, nullptr));
    assert(match_sel_str("header:has(> .badge)", &header, &cb, nullptr, nullptr));
    assert(match_sel_str("header:has(+ p.active)", &header, &cb, nullptr, nullptr));
    assert(!match_sel_str("header:has(+ section)", &header, &cb, nullptr, nullptr));
    assert(match_sel_str("header:has(~ footer.end)", &header, &cb, nullptr, nullptr));

    /* CSS Nesting `&` callback + specificity accumulation */
    KatanaOutput *parent_out = parse_str("div#app", KatanaParserModeSelector);
    KatanaOutput *nested_out = parse_str("&:active", KatanaParserModeSelector);
    NestCtx nctx = { .parent_sel = parent_out->selectors->data[0], .cb = &cb };
    KatanaMatchCallbacks nest_cb = cb;
    nest_cb.match_nesting = tn_match_nesting;
    unsigned nest_sp = 0;
    assert(katana_match_selector_list(nested_out->selectors, &root, &nest_cb, &nctx, &nest_sp));
    /* div#app (0x010001) + :active (0x000100) = 0x010101 */
    assert(nest_sp == 0x010101u);
    katana_destroy_output(parent_out);
    katana_destroy_output(nested_out);

    /* Selector list picks highest matching specificity */
    unsigned best_sp = 0;
    assert(match_sel_str("div, #app, .root", &root, &cb, nullptr, &best_sp));
    assert(best_sp == 0x010000u);

    /* Tree queries: katana_query_first & katana_query_all (document order + early stop) */
    {
        KatanaOutput *q_item = parse_str(".item", KatanaParserModeSelector);
        unsigned first_sp = 0;
        const void *first = katana_query_first(q_item->selectors, &root, &cb, nullptr, &first_sp);
        assert(first == &header);
        assert(first_sp == 0x000100u);

        /* NULL visitor counts all matching nodes */
        size_t total_items = katana_query_all(q_item->selectors, &root, &cb, nullptr, nullptr, nullptr);
        assert(total_items == 3);

        /* Visitor returning false stops traversal early */
        TestCollectCtx all_ctx = { .limit = 4 };
        size_t n_all = katana_query_all(q_item->selectors, &root, &cb, nullptr,
                                        tn_collect_visitor, &all_ctx);
        assert(n_all == 3 && all_ctx.count == 3);
        assert(all_ctx.nodes[0] == &header);
        assert(all_ctx.nodes[1] == &para);
        assert(all_ctx.nodes[2] == &section);

        TestCollectCtx lim_ctx = { .limit = 2 };
        size_t n_lim = katana_query_all(q_item->selectors, &root, &cb, nullptr,
                                        tn_collect_visitor, &lim_ctx);
        assert(n_lim == 2 && lim_ctx.count == 2);
        assert(lim_ctx.nodes[0] == &header && lim_ctx.nodes[1] == &para);

        katana_destroy_output(q_item);
    }

    /* katana_closest: self match, ancestor match, miss, and null safety */
    {
        KatanaOutput *q_self = parse_str("span.badge", KatanaParserModeSelector);
        KatanaOutput *q_anc = parse_str("div#app", KatanaParserModeSelector);
        KatanaOutput *q_miss = parse_str("footer", KatanaParserModeSelector);
        unsigned sp = 0;
        assert(katana_closest(q_self->selectors, &badge, &cb, nullptr, &sp) == &badge);
        assert(sp == 0x000101u);
        assert(katana_closest(q_anc->selectors, &badge, &cb, nullptr, &sp) == &root);
        assert(sp == 0x010001u);
        assert(katana_closest(q_miss->selectors, &badge, &cb, nullptr, nullptr) == nullptr);
        assert(katana_closest(nullptr, &badge, &cb, nullptr, nullptr) == nullptr);
        katana_destroy_output(q_self);
        katana_destroy_output(q_anc);
        katana_destroy_output(q_miss);
    }

    /* katana_selector_get_key: rightmost compound priority ID > CLASS > TAG > UNIVERSAL */
    {
        struct {
            const char *sel;
            KatanaSelectorKeyKind kind;
            const char *val;
        } key_cases[] = {
            { "div#app.root", KatanaSelectorKeyId, "app" },
            { "#ancestor > ul li.active:hover", KatanaSelectorKeyClass, "active" },
            { "#ancestor > header + p:not(.end)", KatanaSelectorKeyTag, "p" },
            { "#ancestor > *:hover", KatanaSelectorKeyUniversal, nullptr },
            { ":is(.a, .b)", KatanaSelectorKeyUniversal, nullptr },
            { "div:is(.a, .b)", KatanaSelectorKeyTag, "div" },
            { "&.active", KatanaSelectorKeyClass, "active" },
            { "&", KatanaSelectorKeyUniversal, nullptr },
        };
        for (size_t i = 0; i < sizeof(key_cases) / sizeof(key_cases[0]); ++i) {
            KatanaOutput *ko = parse_str(key_cases[i].sel, KatanaParserModeSelector);
            assert(ko->errors.length == 0 && ko->selectors != nullptr && ko->selectors->length == 1);
            KatanaSelectorKey k = katana_selector_get_key(ko->selectors->data[0]);
            assert(k.kind == key_cases[i].kind);
            if (key_cases[i].val == nullptr)
                assert(k.value == nullptr);
            else
                assert(k.value != nullptr && strcmp(k.value, key_cases[i].val) == 0);
            katana_destroy_output(ko);
        }
        KatanaSelectorKey nk = katana_selector_get_key(nullptr);
        assert(nk.kind == KatanaSelectorKeyUniversal && nk.value == nullptr);
    }

    /* Null safety */
    assert(!katana_match_selector(nullptr, &root, &cb, nullptr, nullptr));
    assert(!katana_match_selector_list(nullptr, &root, &cb, nullptr, nullptr));
    assert(katana_query_first(nullptr, &root, &cb, nullptr, nullptr) == nullptr);
    assert(katana_query_all(nullptr, &root, &cb, nullptr, nullptr, nullptr) == 0);
}

int main (void) {
    test_stylesheet_rules();
    test_fragment_modes();
    test_error_recovery();
    test_custom_properties_and_hex_alpha();
    test_is_and_where_selectors();
    test_empty_declarations();
    test_important_edge_cases();
    test_unknown_at_rules_and_eof();
    test_qualified_rules_and_single_declaration();
    test_comments();
    test_units_math_functions_and_api();
    test_calc_var_raw_formatting_and_charset();
    test_file_stream_over_16kb();
    test_supports_and_lexer_state();
    test_escaped_strings();
    test_namespaces_and_attrib_flags();
    test_content_pseudo_no_cycle();
    test_keyframes_percentage_and_from_to();
    test_large_integers_and_embedded_nul();
    test_multiline_comment_locations();
    test_dump_edge_cases();
    test_lower_bound_prefix_pseudos();
    test_signed_dimensions_and_bare_hash();
    test_unquoted_url_escapes_and_eof_comment();
    test_selector_and_value_functions();
    test_null_api_inputs_and_ascii_folding();
    test_namespace_and_scratch_reset();
    test_empty_media_rules();
    test_string_escaping_roundtrip();
    test_calc_comments_and_var_empty_fallback();
    test_uri_and_import_quoting();
    test_uppercase_pseudo_and_media_error_dump();
    test_locale_independent_numbers_and_scientific();
    test_nth_lexer_scoping();
    test_any_unknown_and_functional_pseudos();
    test_specificity_pseudo_elements_host_and_saturation();
    test_page_keyframes_list_bang_calc_mq4_and_fragment_cols();
    test_layer_and_supports_ast();
    test_mq4_ranges_or_and_parens();
    test_selectors4_has_nth_of_and_nesting_amp();
    test_css_nesting();
    test_values4_units_math_and_grid_brackets();
    test_import_layer_supports_and_namespaces();
    test_container_scope_property_and_starting_style();
    test_page_counter_position_view_transition_and_fonts();
    test_selectors4_pseudos_lang_forgiving_and_supports_nth();
    test_custom_property_declaration_values();
    test_syntax3_escapes_preprocessing_bad_tokens_and_var_fallback();
    test_nesting_bare_type_selectors_and_general_enclosed();
    test_container_lists_ordering_column_combinator_and_modern_drafts();
    test_cssom_ident_escaping_bom_and_nth_ab();
    test_selector_matcher();
    puts("All katana tests passed.");
    return 0;
}
