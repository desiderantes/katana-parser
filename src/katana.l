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
hexcolor        {h}{3}|{h}{4}|{h}{6}|{h}{8}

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

<mediaquery>"not"               {KATANA_TOKEN(KATANA_CSS_MEDIA_NOT)}
<mediaquery>"only"              {KATANA_TOKEN(KATANA_CSS_MEDIA_ONLY)}
<mediaquery>"and"               {KATANA_TOKEN(KATANA_CSS_MEDIA_AND)}
<mediaquery>"or"                {KATANA_TOKEN(KATANA_CSS_MEDIA_OR)}
<mediaquery>"<="                {KATANA_TOKEN(KATANA_CSS_MEDIA_LE)}
<mediaquery>">="                {KATANA_TOKEN(KATANA_CSS_MEDIA_GE)}

<supports>"not"                 {KATANA_TOKEN(KATANA_CSS_SUPPORTS_NOT)}
<supports>"and"                 {KATANA_TOKEN(KATANA_CSS_SUPPORTS_AND)}
<supports>"or"                  {KATANA_TOKEN(KATANA_CSS_SUPPORTS_OR)}
<supports>"selector("           {KATANA_TOKEN(KATANA_CSS_SUPPORTS_SELECTOR)}

<nth>"of"                       {BEGIN(INITIAL); KATANA_TOKEN(KATANA_CSS_OF)}

{string}                        {KATANA_TOKEN(KATANA_CSS_STRING)}
{ident}                         {KATANA_TOKEN(KATANA_CSS_IDENT)}
<nth>{nth}                      {KATANA_TOKEN(KATANA_CSS_NTH)}

"#"{h}+                         {KATANA_TOKEN(KATANA_CSS_HEX)}
"#"{ident}                      {KATANA_TOKEN(KATANA_CSS_IDSEL)}

"@import"                       {BEGIN(mediaquery); KATANA_TOKEN(KATANA_CSS_IMPORT_SYM)}
"@media"                        {BEGIN(mediaquery); KATANA_TOKEN(KATANA_CSS_MEDIA_SYM)}
"@font-face"                    {KATANA_TOKEN(KATANA_CSS_FONT_FACE_SYM)}
"@charset"                      {KATANA_TOKEN(KATANA_CSS_CHARSET_SYM)}
"@namespace"                    {KATANA_TOKEN(KATANA_CSS_NAMESPACE_SYM)}
"@keyframes"                    |
"@-webkit-keyframes"            {KATANA_TOKEN(KATANA_CSS_KEYFRAMES_SYM)}
"@supports"                     {BEGIN(supports); KATANA_TOKEN(KATANA_CSS_SUPPORTS_SYM)}
"@layer"                        {KATANA_TOKEN(KATANA_CSS_LAYER_SYM)}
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
{num}%                          {KATANA_TOKEN(KATANA_CSS_PERCENTAGE)}
{intnum}                        {KATANA_TOKEN(KATANA_CSS_INTEGER)}
{num}                           {KATANA_TOKEN(KATANA_CSS_FLOATTOKEN)}
{num}{ident}                    {KATANA_TOKEN(KATANA_CSS_DIMEN)}
{num}{ident}\+                  {KATANA_TOKEN(KATANA_CSS_INVALIDDIMEN)}

"url("{w}{string}{w}")"         {KATANA_TOKEN(KATANA_CSS_URI)}
"url("{w}{url}{w}")"            {KATANA_TOKEN(KATANA_CSS_URI)}
"any("                          {KATANA_TOKEN(KATANA_CSS_ANYFUNCTION)}
"is("                           {KATANA_TOKEN(KATANA_CSS_ISFUNCTION)}
"where("                        {KATANA_TOKEN(KATANA_CSS_WHEREFUNCTION)}
"cue("                          {KATANA_TOKEN(KATANA_CSS_CUEFUNCTION)}
"not("                          {KATANA_TOKEN(KATANA_CSS_NOTFUNCTION)}
"has("                          {KATANA_TOKEN(KATANA_CSS_HASFUNCTION)}
"calc("                         |
"-webkit-calc("                 {KATANA_TOKEN(KATANA_CSS_CALCFUNCTION)}
"host("                         {KATANA_TOKEN(KATANA_CSS_HOSTFUNCTION)}
"host-context("                 {KATANA_TOKEN(KATANA_CSS_HOSTCONTEXTFUNCTION)}
<INITIAL>"nth-child("           |
<INITIAL>"nth-last-child("      |
<INITIAL>"nth-of-type("         |
<INITIAL>"nth-last-of-type("    {BEGIN(nth); KATANA_TOKEN(KATANA_CSS_FUNCTION)}
{ident}"("                      {KATANA_TOKEN(KATANA_CSS_FUNCTION)}

U\+{range}                      {KATANA_TOKEN(KATANA_CSS_UNICODERANGE)}
U\+{h}{1,6}-{h}{1,6}            {KATANA_TOKEN(KATANA_CSS_UNICODERANGE)}

<mediaquery,supports>"{"        |
<mediaquery,supports>";"        {BEGIN(INITIAL); KATANA_TOKEN(*yytext)}
<nth>")"                        |
<nth>";"                        |
<nth>"{"                        |
<nth>"}"                        {BEGIN(INITIAL); KATANA_TOKEN((unsigned char) *yytext)}
\x00                            {KATANA_TOKEN(KATANA_CSS_INVALIDDIMEN)}
.                               {KATANA_TOKEN((unsigned char) *yytext)}

%%

void *katanaalloc(yy_size_t size, yyscan_t yyscanner)
{
    (void)yyscanner;
    return calloc(1, size);
}
