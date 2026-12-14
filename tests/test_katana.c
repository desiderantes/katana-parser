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
#include <stdint.h>
#include <stdio.h>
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
    KatanaOutput *out = parse_str("@layer base { .a { color: red; } } .b { color: blue; }",
                                  KatanaParserModeStylesheet);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 2);
    KatanaRule *r0 = out->stylesheet->rules.data[0];
    KatanaRule *r1 = out->stylesheet->rules.data[1];
    assert(r0->type == KatanaRuleUnknown && strcmp(r0->name, "@layer") == 0);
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
    assert(strcmp(v_a->string, "hello \\\"world\\\"") == 0);

    KatanaStyleRule *r_b = out->stylesheet->rules.data[1];
    KatanaDeclaration *d_b = r_b->declarations->data[0];
    KatanaValue *v_b = d_b->values->data[0];
    assert(strcmp(v_b->string, "path\\\\to\\\\file") == 0);

    KatanaStyleRule *r_c = out->stylesheet->rules.data[2];
    assert(r_c->declarations->length == 2);
    KatanaDeclaration *d_c0 = r_c->declarations->data[0];
    KatanaDeclaration *d_c1 = r_c->declarations->data[1];
    assert(strcmp(((KatanaValue *) d_c0->values->data[0])->string, "trailing\\\\") == 0);
    assert(strcmp(d_c1->property, "color") == 0);

    KatanaStyleRule *r_d = out->stylesheet->rules.data[3];
    KatanaDeclaration *d_d = r_d->declarations->data[0];
    assert(strcmp(((KatanaValue *) d_d->values->data[0])->string, "it\\'s \\\\fine") == 0);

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
    assert(a6->data->bits.attributeMatchType == KatanaAttributeMatchTypeCaseSensitive);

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
    assert(s0->specificity == 0x201);
    assert(s0->specificity == katana_calc_specificity_for_selector(s0));

    KatanaStyleRule *r1 = out->stylesheet->rules.data[1];
    KatanaSelector *s1 = r1->selectors->data[0];
    size_t hops1 = 0;
    for (KatanaSelector *cur = s1; cur != nullptr; cur = cur->tagHistory) {
        ++hops1;
        assert(hops1 < 10);
    }
    assert(hops1 == 2);
    assert(s1->specificity == 0x200);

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

    static const char with_nul[] = "a { color: red; }\0 skip { y: 1; } b { color: blue; }";
    KatanaOutput *out = katana_parse(with_nul, sizeof(with_nul) - 1, KatanaParserModeStylesheet);
    assert(out != nullptr);
    assert(out->errors.length > 0);
    assert(out->stylesheet != nullptr && out->stylesheet->rules.length == 2);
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
    assert(v0->unit == KATANA_VALUE_DIMENSION && strcmp(v0->string, "-10dvh") == 0);
    assert(strcmp(d0->raw, "-10dvh") == 0);

    KatanaDeclaration *d1 = sr->declarations->data[1];
    KatanaValue *v1 = d1->values->data[0];
    assert(v1->unit == KATANA_VALUE_DIMENSION && strcmp(v1->string, "5svw") == 0);
    assert(strcmp(d1->raw, "5svw") == 0);

    KatanaDeclaration *d2 = sr->declarations->data[2];
    KatanaValue *v2 = d2->values->data[0];
    assert(v2->unit == KATANA_VALUE_DIMENSION && strcmp(v2->string, "-2.5cqh") == 0);
    assert(strcmp(d2->raw, "-2.5cqh") == 0);

    KatanaDeclaration *d3 = sr->declarations->data[3];
    KatanaValue *v3 = d3->values->data[0];
    assert(v3->unit == KATANA_VALUE_PARSER_HEXCOLOR);
    assert(strcmp(d3->raw, "#") == 0);

    katana_destroy_output(out);
}

static void test_unquoted_url_escapes_and_eof_comment (void) {
    KatanaOutput *u = parse_str("div { background: url(foo\\)bar.png); width: 50%%; }\n", KatanaParserModeStylesheet);
    assert(u->stylesheet != nullptr && u->errors.length == 0);
    assert(u->stylesheet->rules.length == 1);
    KatanaStyleRule *sr = u->stylesheet->rules.data[0];
    assert(sr->declarations->length == 2);

    KatanaDeclaration *d_bg = sr->declarations->data[0];
    KatanaValue *v_bg = d_bg->values->data[0];
    assert(v_bg->unit == KATANA_VALUE_URI && strcmp(v_bg->string, "foo\\)bar.png") == 0);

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
        if (i == 2) {
            assert(strcmp(new_v->string, "a\\\"b") == 0);
        } else if (i == 3) {
            assert(strcmp(new_v->string, "a\\\\\\\"b") == 0);
        } else {
            assert(strcmp(new_v->string, orig_v->string) == 0);
        }
    }
    KatanaStyleRule *new_e = reparsed->stylesheet->rules.data[4];
    KatanaSelector *attr = ((KatanaSelector *) new_e->selectors->data[0])->tagHistory;
    assert(attr != nullptr && attr->match == KatanaSelectorMatchAttributeExact);
    assert(strcmp(attr->data->value, "x\\\"y") == 0);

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
        "url(\"foo\\)bar.png\")",
    };
    for (size_t i = 0; i < 4; ++i) {
        KatanaDeclaration *d = sr->declarations->data[i];
        assert(strcmp(d->raw, expected_raw[i]) == 0);
    }

    char dump[1024];
    dump_output(out, dump, sizeof(dump));
    assert(strstr(dump, "@import url(\"a b.css\") screen;") != nullptr);
    assert(strstr(dump, "mask: url(\"foo\\)bar.png\");") != nullptr);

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
    puts("All katana tests passed.");
    return 0;
}
