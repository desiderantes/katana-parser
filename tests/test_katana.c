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
    puts("All katana tests passed.");
    return 0;
}
