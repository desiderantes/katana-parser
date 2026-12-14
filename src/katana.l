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

%option case-insensitive
%option noyywrap
%option reentrant
%option bison-bridge
%option yylineno
%option prefix="katana"
%option noyyalloc
%option nounput
%option noinput
%option stack
%option noyy_top_state

%top{
#include "katana.tab.h"

/* Substitute the type names.  */
#define YYSTYPE         KATANASTYPE
#define YYLTYPE         KATANALTYPE

#define YY_DECL int katanalex \
            (YYSTYPE * yylval_param, YYLTYPE* yylloc, yyscan_t yyscanner, void* parser)
}

%{
#define katanaHEADER_H 1
#include "tokenizer.h"

#define KATANA_TOKEN(x) katana_tokenize(yylval, yylloc, yyscanner, parser, x); return (x);

#define YY_USER_ACTION \
        yycolumn = katana_update_location(parser, yylloc, yytext, (size_t) yyleng, yycolumn, yylineno);

static bool katana_should_emit_nested_ident(void *parser_ptr, yyscan_t yyscanner);
%}

%s mediaquery
%s supports
%s nth

h               [0-9a-f]
nonascii        [\200-\377]
unicode         \\{h}{1,6}[ \t\r\n\f]?
escape          {unicode}|\\[ -~\200-\377]
nmstart         [_a-z]|{nonascii}|{escape}
nmchar          [_a-z0-9-]|{nonascii}|{escape}
string1         \"([^\x00\n\r\f\\"]|\\{nl}|{escape})*\"
string2         \'([^\x00\n\r\f\\']|\\{nl}|{escape})*\'
badstring1      \"([^\x00\n\r\f\\"]|\\{nl}|{escape})*
badstring2      \'([^\x00\n\r\f\\']|\\{nl}|{escape})*
hexcolor        {h}{3}|{h}{4}|{h}{6}|{h}{8}

customident     --{nmchar}*
ident           (--|-?{nmstart}){nmchar}*
name            {nmchar}+
num             ([0-9]+|[0-9]*"."[0-9]+)(e[\+-]?[0-9]+)?
intnum          [0-9]+
string          {string1}|{string2}
url             ([^\x00-\x20"'()\\\x7f]|{escape})*
w               [ \t\r\n\f]*
nl              \n|\r\n|\r|\f
range           \?{1,6}|{h}(\?{0,5}|{h}(\?{0,4}|{h}(\?{0,3}|{h}(\?{0,2}|{h}(\??|{h})))))
nth             [\+-]?{intnum}*n([\t \r\n\f]*[\+-][\t \r\n\f]*{intnum})?

%%

\/\*[^*]*\*+([^/*][^*]*\*+)*\/  { katana_record_comment(parser, yytext, (size_t)yyleng, yylloc); }
\/\*[^*]*(\*+[^/*][^*]*)*\**    { katana_record_comment(parser, yytext, (size_t)yyleng, yylloc); }

[ \t\r\n\f]+                    {KATANA_TOKEN(KATANA_CSS_WHITESPACE)}

"<!--"                          {KATANA_TOKEN(KATANA_CSS_SGML_CD)}
"-->"                           {KATANA_TOKEN(KATANA_CSS_SGML_CD)}
"~="                            {KATANA_TOKEN(KATANA_CSS_INCLUDES)}
"|="                            {KATANA_TOKEN(KATANA_CSS_DASHMATCH)}
"^="                            {KATANA_TOKEN(KATANA_CSS_BEGINSWITH)}
"$="                            {KATANA_TOKEN(KATANA_CSS_ENDSWITH)}
"*="                            {KATANA_TOKEN(KATANA_CSS_CONTAINS)}
"||"                            {KATANA_TOKEN(KATANA_CSS_COLUMN_COMBINATOR)}

<mediaquery>"not"               {KATANA_TOKEN(KATANA_CSS_MEDIA_NOT)}
<mediaquery>"only"              {KATANA_TOKEN(KATANA_CSS_MEDIA_ONLY)}
<mediaquery>"and"               {KATANA_TOKEN(KATANA_CSS_MEDIA_AND)}
<mediaquery>"or"                {KATANA_TOKEN(KATANA_CSS_MEDIA_OR)}
<mediaquery>"<="                {KATANA_TOKEN(KATANA_CSS_MEDIA_LE)}
<mediaquery>">="                {KATANA_TOKEN(KATANA_CSS_MEDIA_GE)}
<mediaquery>"layer"             {KATANA_TOKEN(KATANA_CSS_IMPORT_LAYER)}
<mediaquery>"layer("            {KATANA_TOKEN(KATANA_CSS_IMPORT_LAYER_FUNC)}
<mediaquery>"supports("         {KATANA_TOKEN(KATANA_CSS_IMPORT_SUPPORTS)}
<mediaquery>"style("            {KATANA_TOKEN(KATANA_CSS_CONTAINER_STYLE)}

<supports>"not"                 {KATANA_TOKEN(KATANA_CSS_SUPPORTS_NOT)}
<supports>"and"                 {KATANA_TOKEN(KATANA_CSS_SUPPORTS_AND)}
<supports>"or"                  {KATANA_TOKEN(KATANA_CSS_SUPPORTS_OR)}
<mediaquery,supports>"selector("    {KATANA_TOKEN(KATANA_CSS_SUPPORTS_SELECTOR)}
<mediaquery,supports>"font-tech("   {KATANA_TOKEN(KATANA_CSS_SUPPORTS_FONT_TECH)}
<mediaquery,supports>"font-format(" {KATANA_TOKEN(KATANA_CSS_SUPPORTS_FONT_FORMAT)}

<nth>"of"                       {yy_pop_state(yyscanner); KATANA_TOKEN(KATANA_CSS_OF)}

{string}                        {KATANA_TOKEN(KATANA_CSS_STRING)}
{badstring1}\n                  {yyless(yyleng - 1); KATANA_TOKEN(KATANA_CSS_BAD_STRING)}
{badstring2}\n                  {yyless(yyleng - 1); KATANA_TOKEN(KATANA_CSS_BAD_STRING)}
{badstring1}                    {KATANA_TOKEN(KATANA_CSS_STRING)}
{badstring2}                    {KATANA_TOKEN(KATANA_CSS_STRING)}
{customident}                   {KATANA_TOKEN(KATANA_CSS_CUSTOM_IDENT)}
{ident}                         {
                                    int tok = (YY_START == INITIAL && katana_should_emit_nested_ident(parser, yyscanner))
                                                  ? KATANA_CSS_NESTED_IDENT
                                                  : KATANA_CSS_IDENT;
                                    KATANA_TOKEN(tok)
                                }
<nth>{nth}                      {KATANA_TOKEN(KATANA_CSS_NTH)}

"#"{h}+                         {KATANA_TOKEN(KATANA_CSS_HEX)}
"#"{ident}                      {KATANA_TOKEN(KATANA_CSS_IDSEL)}

"@import"                       {BEGIN(mediaquery); KATANA_TOKEN(KATANA_CSS_IMPORT_SYM)}
"@page"                         {KATANA_TOKEN(KATANA_CSS_PAGE_SYM)}
"@media"                        {BEGIN(mediaquery); KATANA_TOKEN(KATANA_CSS_MEDIA_SYM)}
"@font-face"                    {KATANA_TOKEN(KATANA_CSS_FONT_FACE_SYM)}
"@charset"                      {KATANA_TOKEN(KATANA_CSS_CHARSET_SYM)}
"@namespace"                    {KATANA_TOKEN(KATANA_CSS_NAMESPACE_SYM)}
"@keyframes"                    |
"@-webkit-keyframes"            {KATANA_TOKEN(KATANA_CSS_KEYFRAMES_SYM)}
"@supports"                     {BEGIN(supports); KATANA_TOKEN(KATANA_CSS_SUPPORTS_SYM)}
"@layer"                        {KATANA_TOKEN(KATANA_CSS_LAYER_SYM)}
"@container"                    {BEGIN(mediaquery); KATANA_TOKEN(KATANA_CSS_CONTAINER_SYM)}
"@scope"                        {KATANA_TOKEN(KATANA_CSS_SCOPE_SYM)}
"@property"                     {KATANA_TOKEN(KATANA_CSS_PROPERTY_SYM)}
"@starting-style"               {KATANA_TOKEN(KATANA_CSS_STARTING_STYLE_SYM)}
"@counter-style"                {KATANA_TOKEN(KATANA_CSS_COUNTER_STYLE_SYM)}
"@position-try"                 {KATANA_TOKEN(KATANA_CSS_POSITION_TRY_SYM)}
"@view-transition"              {KATANA_TOKEN(KATANA_CSS_VIEW_TRANSITION_SYM)}
"@font-palette-values"          {KATANA_TOKEN(KATANA_CSS_FONT_PALETTE_VALUES_SYM)}
"@font-feature-values"          {KATANA_TOKEN(KATANA_CSS_FONT_FEATURE_VALUES_SYM)}
"@-internal-rule"               {KATANA_TOKEN(KATANA_INTERNAL_RULE_SYM)}
"@-internal-decls"              {KATANA_TOKEN(KATANA_INTERNAL_DECLS_SYM)}
"@-internal-decl"               {KATANA_TOKEN(KATANA_INTERNAL_DECL_SYM)}
"@-internal-value"              {KATANA_TOKEN(KATANA_INTERNAL_VALUE_SYM)}
"@-internal-selector"           {KATANA_TOKEN(KATANA_INTERNAL_SELECTOR_SYM)}
"@-internal-media-list"         {BEGIN(mediaquery); KATANA_TOKEN(KATANA_INTERNAL_MEDIALIST_SYM)}
"@-internal-keyframe-rule"      {KATANA_TOKEN(KATANA_INTERNAL_KEYFRAME_RULE_SYM)}
"@-internal-keyframe-key-list"  {KATANA_TOKEN(KATANA_INTERNAL_KEYFRAME_KEY_LIST_SYM)}
"@-internal-supports-condition" {KATANA_TOKEN(KATANA_INTERNAL_SUPPORTS_CONDITION_SYM)}
"@"{ident}                      {KATANA_TOKEN(KATANA_CSS_ATKEYWORD)}

{num}rem                        {KATANA_TOKEN(KATANA_CSS_REMS)}
{num}ch                         {KATANA_TOKEN(KATANA_CSS_CHS)}
{num}em                         {KATANA_TOKEN(KATANA_CSS_EMS)}
{num}ex                         {KATANA_TOKEN(KATANA_CSS_EXS)}
{num}px                         {KATANA_TOKEN(KATANA_CSS_PXS)}
{num}cm                         {KATANA_TOKEN(KATANA_CSS_CMS)}
{num}mm                         {KATANA_TOKEN(KATANA_CSS_MMS)}
{num}in                         {KATANA_TOKEN(KATANA_CSS_INS)}
{num}pt                         {KATANA_TOKEN(KATANA_CSS_PTS)}
{num}pc                         {KATANA_TOKEN(KATANA_CSS_PCS)}
{num}deg                        {KATANA_TOKEN(KATANA_CSS_DEGS)}
{num}rad                        {KATANA_TOKEN(KATANA_CSS_RADS)}
{num}grad                       {KATANA_TOKEN(KATANA_CSS_GRADS)}
{num}turn                       {KATANA_TOKEN(KATANA_CSS_TURNS)}
{num}ms                         {KATANA_TOKEN(KATANA_CSS_MSECS)}
{num}s                          {KATANA_TOKEN(KATANA_CSS_SECS)}
{num}Hz                         {KATANA_TOKEN(KATANA_CSS_HERTZ)}
{num}kHz                        {KATANA_TOKEN(KATANA_CSS_KHERTZ)}
{num}vw                         {KATANA_TOKEN(KATANA_CSS_VW)}
{num}vh                         {KATANA_TOKEN(KATANA_CSS_VH)}
{num}vmin                       {KATANA_TOKEN(KATANA_CSS_VMIN)}
{num}vmax                       {KATANA_TOKEN(KATANA_CSS_VMAX)}
{num}dppx                       {KATANA_TOKEN(KATANA_CSS_DPPX)}
{num}dpi                        {KATANA_TOKEN(KATANA_CSS_DPI)}
{num}dpcm                       {KATANA_TOKEN(KATANA_CSS_DPCM)}
{num}fr                         {KATANA_TOKEN(KATANA_CSS_FR)}
{num}svmin                      {KATANA_TOKEN(KATANA_CSS_SVMIN)}
{num}svmax                      {KATANA_TOKEN(KATANA_CSS_SVMAX)}
{num}lvmin                      {KATANA_TOKEN(KATANA_CSS_LVMIN)}
{num}lvmax                      {KATANA_TOKEN(KATANA_CSS_LVMAX)}
{num}dvmin                      {KATANA_TOKEN(KATANA_CSS_DVMIN)}
{num}dvmax                      {KATANA_TOKEN(KATANA_CSS_DVMAX)}
{num}cqmin                      {KATANA_TOKEN(KATANA_CSS_CQMIN)}
{num}cqmax                      {KATANA_TOKEN(KATANA_CSS_CQMAX)}
{num}rcap                       {KATANA_TOKEN(KATANA_CSS_RCAP)}
{num}svw                        {KATANA_TOKEN(KATANA_CSS_SVW)}
{num}svh                        {KATANA_TOKEN(KATANA_CSS_SVH)}
{num}svi                        {KATANA_TOKEN(KATANA_CSS_SVI)}
{num}svb                        {KATANA_TOKEN(KATANA_CSS_SVB)}
{num}lvw                        {KATANA_TOKEN(KATANA_CSS_LVW)}
{num}lvh                        {KATANA_TOKEN(KATANA_CSS_LVH)}
{num}lvi                        {KATANA_TOKEN(KATANA_CSS_LVI)}
{num}lvb                        {KATANA_TOKEN(KATANA_CSS_LVB)}
{num}dvw                        {KATANA_TOKEN(KATANA_CSS_DVW)}
{num}dvh                        {KATANA_TOKEN(KATANA_CSS_DVH)}
{num}dvi                        {KATANA_TOKEN(KATANA_CSS_DVI)}
{num}dvb                        {KATANA_TOKEN(KATANA_CSS_DVB)}
{num}cqw                        {KATANA_TOKEN(KATANA_CSS_CQW)}
{num}cqh                        {KATANA_TOKEN(KATANA_CSS_CQH)}
{num}cqi                        {KATANA_TOKEN(KATANA_CSS_CQI)}
{num}cqb                        {KATANA_TOKEN(KATANA_CSS_CQB)}
{num}rlh                        {KATANA_TOKEN(KATANA_CSS_RLH)}
{num}cap                        {KATANA_TOKEN(KATANA_CSS_CAP)}
{num}rex                        {KATANA_TOKEN(KATANA_CSS_REX)}
{num}rch                        {KATANA_TOKEN(KATANA_CSS_RCH)}
{num}ric                        {KATANA_TOKEN(KATANA_CSS_RIC)}
{num}vi                         {KATANA_TOKEN(KATANA_CSS_VI)}
{num}vb                         {KATANA_TOKEN(KATANA_CSS_VB)}
{num}lh                         {KATANA_TOKEN(KATANA_CSS_LH)}
{num}ic                         {KATANA_TOKEN(KATANA_CSS_IC)}
{num}q                          {KATANA_TOKEN(KATANA_CSS_Q)}
{num}x                          {KATANA_TOKEN(KATANA_CSS_X)}
{num}%                          {KATANA_TOKEN(KATANA_CSS_PERCENTAGE)}
{intnum}                        {KATANA_TOKEN(KATANA_CSS_INTEGER)}
{num}                           {KATANA_TOKEN(KATANA_CSS_FLOATTOKEN)}
{num}{ident}                    {KATANA_TOKEN(KATANA_CSS_DIMEN)}
{num}{ident}\+                  {KATANA_TOKEN(KATANA_CSS_INVALIDDIMEN)}

"url("{w}{string}{w}")"         {KATANA_TOKEN(KATANA_CSS_URI)}
"url("{w}{url}{w}")"            {KATANA_TOKEN(KATANA_CSS_URI)}
"url("/({w}{string}{w}[^ \t\r\n\f)]) {KATANA_TOKEN(KATANA_CSS_FUNCTION)}
"url("{w}[^\n"')\\]*[^ \t\r\n\f"'()\\]+{w}[^)]*\) {KATANA_TOKEN(KATANA_CSS_BAD_URL)}
"any("                          {KATANA_TOKEN(KATANA_CSS_ANYFUNCTION)}
"is("                           {KATANA_TOKEN(KATANA_CSS_ISFUNCTION)}
"where("                        {KATANA_TOKEN(KATANA_CSS_WHEREFUNCTION)}
"cue("                          {KATANA_TOKEN(KATANA_CSS_CUEFUNCTION)}
"not("                          {KATANA_TOKEN(KATANA_CSS_NOTFUNCTION)}
"has("                          {KATANA_TOKEN(KATANA_CSS_HASFUNCTION)}
"calc("                         |
"-webkit-calc("                 {KATANA_TOKEN(KATANA_CSS_CALCFUNCTION)}
"min("                          |
"max("                          |
"clamp("                        |
"round("                        |
"mod("                          |
"rem("                          |
"abs("                          |
"sign("                         |
"sin("                          |
"cos("                          |
"tan("                          |
"asin("                         |
"acos("                         |
"atan("                         |
"atan2("                        |
"pow("                          |
"sqrt("                         |
"hypot("                        |
"log("                          |
"exp("                          |
"calc-size("                    {KATANA_TOKEN(KATANA_CSS_MATHFUNCTION)}
"var("                          {KATANA_TOKEN(KATANA_CSS_VARFUNCTION)}
"if("                           {KATANA_TOKEN(KATANA_CSS_IFFUNCTION)}
"host("                         {KATANA_TOKEN(KATANA_CSS_HOSTFUNCTION)}
"host-context("                 {KATANA_TOKEN(KATANA_CSS_HOSTCONTEXTFUNCTION)}
<INITIAL,mediaquery,supports>"nth-child("        |
<INITIAL,mediaquery,supports>"nth-last-child("   |
<INITIAL,mediaquery,supports>"nth-of-type("      |
<INITIAL,mediaquery,supports>"nth-last-of-type(" {yy_push_state(nth, yyscanner); KATANA_TOKEN(KATANA_CSS_FUNCTION)}
{ident}"("                      {KATANA_TOKEN(KATANA_CSS_FUNCTION)}

U\+{range}                      {KATANA_TOKEN(KATANA_CSS_UNICODERANGE)}
U\+{h}{1,6}-{h}{1,6}            {KATANA_TOKEN(KATANA_CSS_UNICODERANGE)}

<mediaquery,supports>"{"        |
<mediaquery,supports>";"        {BEGIN(INITIAL); KATANA_TOKEN(*yytext)}
<nth>")"                        {yy_pop_state(yyscanner); KATANA_TOKEN((unsigned char) *yytext)}
<nth>";"                        |
<nth>"{"                        |
<nth>"}"                        {while (yyg->yy_start_stack_ptr > 0) yy_pop_state(yyscanner); BEGIN(INITIAL); KATANA_TOKEN((unsigned char) *yytext)}
\x00                            {KATANA_TOKEN(KATANA_CSS_INVALIDDIMEN)}
.                               {KATANA_TOKEN((unsigned char) *yytext)}

%%

void *katanaalloc(yy_size_t size, yyscan_t yyscanner)
{
    (void)yyscanner;
    return calloc(1, size);
}

static bool katana_should_emit_nested_ident(void *parser_ptr, yyscan_t yyscanner)
{
    KatanaParser *p = parser_ptr;
    if (nullptr == p || p->brace_depth <= 0)
        return false;
    if (p->prev_sig_token != '{' && p->prev_sig_token != ';' && p->prev_sig_token != '}')
        return false;

    struct yyguts_t *yyg = (struct yyguts_t *) yyscanner;
    if (nullptr == YY_CURRENT_BUFFER_LVALUE)
        return false;

    const char *base = yyg->yy_c_buf_p;
    const char *end = &YY_CURRENT_BUFFER_LVALUE->yy_ch_buf[yyg->yy_n_chars];
    if (nullptr == base || base >= end)
        return false;

    size_t rem = (size_t) (end - base);
    int paren = 0;
    int bracket = 0;
    for (size_t i = 0; i < rem; ++i) {
        char c = (i == 0) ? yyg->yy_hold_char : base[i];
        if (c == '/' && i + 1 < rem) {
            char next = base[i + 1];
            if (next == '*') {
                i += 2;
                while (i + 1 < rem && !(base[i] == '*' && base[i + 1] == '/'))
                    ++i;
                if (i + 1 < rem)
                    ++i;
                continue;
            }
        }
        if (c == '"' || c == '\'') {
            char quote = c;
            ++i;
            while (i < rem) {
                char sc = base[i];
                if (sc == '\\' && i + 1 < rem) {
                    i += 2;
                    continue;
                }
                if (sc == quote || sc == '\n')
                    break;
                ++i;
            }
            continue;
        }
        if (c == '\\' && i + 1 < rem) {
            ++i;
            continue;
        }
        if (c == '(') {
            ++paren;
        } else if (c == ')') {
            if (paren > 0)
                --paren;
        } else if (c == '[') {
            ++bracket;
        } else if (c == ']') {
            if (bracket > 0)
                --bracket;
        } else if (paren == 0 && bracket == 0) {
            if (c == '{')
                return true;
            if (c == ';' || c == '}')
                return false;
        }
    }
    return false;
}
