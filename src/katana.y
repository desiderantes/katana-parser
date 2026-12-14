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

%define api.pure full
%define api.prefix {katana}
%locations
%parse-param { void* scanner }
%parse-param { struct KatanaInternalParser * parser }
%lex-param { void* scanner }
%lex-param { struct KatanaInternalParser * parser }

%code requires {
#include "foundation.h"
#include "katana.h"
}

%{
#include "tokenizer.h"

extern int katanalex(KATANASTYPE* yylval_param, KATANALTYPE* yylloc, yyscan_t yyscanner, void* parser);

#define YYENABLE_NLS 0
#define YYLTYPE_IS_TRIVIAL 1
#define YYMAXDEPTH 10000

#ifdef KATANA_BISON_DEBUG
#if KATANA_BISON_DEBUG
#ifdef YYDEBUG
#undef YYDEBUG
#define YYDEBUG 1
#endif
int yydebug = 1;
#endif
#endif
%}

%union {
bool boolean;
    char character;
    int integer;
    KatanaParserNumber number;
    KatanaParserString string;

    KatanaRule* rule;
    // The content of the three below HeapVectors are guaranteed to be kept alive by
    // the corresponding parsedRules, floatingMediaQueryExpList, and parsedKeyFrames
    // lists
    KatanaArray* ruleList;
    KatanaArray* mediaQueryExpList;
    KatanaArray* keyframeRuleList;
    KatanaArray* stringList;

    KatanaSelector* selector;
    KatanaArray* selectorList;
    // CSSSelector::MarginBoxType marginBox;
    KatanaSelectorRelation relation;
    KatanaAttributeMatchType attributeMatchType;
    KatanaArray* mediaList;
    KatanaMediaQuery* mediaQuery;
    KatanaMediaQueryRestrictor mediaQueryRestrictor;
    KatanaMediaQueryExp* mediaQueryExp;
    KatanaValue* value;
    KatanaArray* valueList;
    KatanaKeyframe* keyframe;
    KatanaSourcePosition* location;
}

%token TOKEN_EOF 0
%nonassoc LOWEST_PREC
%left UNIMPORTANT_TOK

%token KATANA_CSS_SGML_CD
%token KATANA_CSS_WHITESPACE
%token KATANA_CSS_INCLUDES
%token KATANA_CSS_DASHMATCH
%token KATANA_CSS_BEGINSWITH
%token KATANA_CSS_ENDSWITH
%token KATANA_CSS_CONTAINS
%token KATANA_CSS_COLUMN_COMBINATOR
%token <string> KATANA_CSS_STRING
%token KATANA_CSS_BAD_STRING
%token KATANA_CSS_BAD_URL
%token <string> KATANA_CSS_IDENT
%token <string> KATANA_CSS_CUSTOM_IDENT
%token <string> KATANA_CSS_NESTED_IDENT
%token <string> KATANA_CSS_NTH
%token KATANA_CSS_OF
%token <string> KATANA_CSS_HEX
%token <string> KATANA_CSS_IDSEL
%token KATANA_CSS_IMPORT_SYM
%token KATANA_CSS_PAGE_SYM
%token KATANA_CSS_MEDIA_SYM
%token KATANA_CSS_SUPPORTS_SYM
%token KATANA_CSS_LAYER_SYM
%token KATANA_CSS_CONTAINER_SYM
%token KATANA_CSS_SCOPE_SYM
%token KATANA_CSS_PROPERTY_SYM
%token KATANA_CSS_STARTING_STYLE_SYM
%token KATANA_CSS_COUNTER_STYLE_SYM
%token KATANA_CSS_POSITION_TRY_SYM
%token KATANA_CSS_VIEW_TRANSITION_SYM
%token KATANA_CSS_FONT_PALETTE_VALUES_SYM
%token KATANA_CSS_FONT_FEATURE_VALUES_SYM
%token KATANA_CSS_FONT_FACE_SYM
%token KATANA_CSS_CHARSET_SYM
%token KATANA_CSS_NAMESPACE_SYM
%token KATANA_INTERNAL_DECLS_SYM
%token KATANA_INTERNAL_DECL_SYM
%token KATANA_INTERNAL_MEDIALIST_SYM
%token KATANA_INTERNAL_RULE_SYM
%token KATANA_INTERNAL_SELECTOR_SYM
%token KATANA_INTERNAL_VALUE_SYM
%token KATANA_INTERNAL_KEYFRAME_RULE_SYM
%token KATANA_INTERNAL_KEYFRAME_KEY_LIST_SYM
%token KATANA_INTERNAL_SUPPORTS_CONDITION_SYM
%token KATANA_CSS_KEYFRAMES_SYM
%token <string> KATANA_CSS_ATKEYWORD
%token KATANA_CSS_IMPORTANT_SYM
%token KATANA_CSS_MEDIA_NOT
%token KATANA_CSS_MEDIA_ONLY
%token KATANA_CSS_MEDIA_AND
%token KATANA_CSS_MEDIA_OR
%token KATANA_CSS_MEDIA_LE
%token KATANA_CSS_MEDIA_GE
%token KATANA_CSS_IMPORT_LAYER
%token <string> KATANA_CSS_IMPORT_LAYER_FUNC
%token <string> KATANA_CSS_IMPORT_SUPPORTS
%token <string> KATANA_CSS_CONTAINER_STYLE
%token KATANA_CSS_SUPPORTS_NOT
%token KATANA_CSS_SUPPORTS_AND
%token KATANA_CSS_SUPPORTS_OR
%token <string> KATANA_CSS_SUPPORTS_SELECTOR
%token <string> KATANA_CSS_SUPPORTS_FONT_TECH
%token <string> KATANA_CSS_SUPPORTS_FONT_FORMAT
%token <number> KATANA_CSS_REMS
%token <number> KATANA_CSS_CHS
%token <number> KATANA_CSS_EMS
%token <number> KATANA_CSS_EXS
%token <number> KATANA_CSS_PXS
%token <number> KATANA_CSS_CMS
%token <number> KATANA_CSS_MMS
%token <number> KATANA_CSS_INS
%token <number> KATANA_CSS_PTS
%token <number> KATANA_CSS_PCS
%token <number> KATANA_CSS_DEGS
%token <number> KATANA_CSS_RADS
%token <number> KATANA_CSS_GRADS
%token <number> KATANA_CSS_TURNS
%token <number> KATANA_CSS_MSECS
%token <number> KATANA_CSS_SECS
%token <number> KATANA_CSS_HERTZ
%token <number> KATANA_CSS_KHERTZ
%token <string> KATANA_CSS_DIMEN
%token KATANA_CSS_INVALIDDIMEN
%token <number> KATANA_CSS_PERCENTAGE
%token <number> KATANA_CSS_FLOATTOKEN
%token <number> KATANA_CSS_INTEGER
%token <number> KATANA_CSS_VW
%token <number> KATANA_CSS_VH
%token <number> KATANA_CSS_VMIN
%token <number> KATANA_CSS_VMAX
%token <number> KATANA_CSS_DPPX
%token <number> KATANA_CSS_DPI
%token <number> KATANA_CSS_DPCM
%token <number> KATANA_CSS_FR
%token <number> KATANA_CSS_SVMIN
%token <number> KATANA_CSS_SVMAX
%token <number> KATANA_CSS_LVMIN
%token <number> KATANA_CSS_LVMAX
%token <number> KATANA_CSS_DVMIN
%token <number> KATANA_CSS_DVMAX
%token <number> KATANA_CSS_CQMIN
%token <number> KATANA_CSS_CQMAX
%token <number> KATANA_CSS_RCAP
%token <number> KATANA_CSS_SVW
%token <number> KATANA_CSS_SVH
%token <number> KATANA_CSS_SVI
%token <number> KATANA_CSS_SVB
%token <number> KATANA_CSS_LVW
%token <number> KATANA_CSS_LVH
%token <number> KATANA_CSS_LVI
%token <number> KATANA_CSS_LVB
%token <number> KATANA_CSS_DVW
%token <number> KATANA_CSS_DVH
%token <number> KATANA_CSS_DVI
%token <number> KATANA_CSS_DVB
%token <number> KATANA_CSS_CQW
%token <number> KATANA_CSS_CQH
%token <number> KATANA_CSS_CQI
%token <number> KATANA_CSS_CQB
%token <number> KATANA_CSS_RLH
%token <number> KATANA_CSS_CAP
%token <number> KATANA_CSS_REX
%token <number> KATANA_CSS_RCH
%token <number> KATANA_CSS_RIC
%token <number> KATANA_CSS_VI
%token <number> KATANA_CSS_VB
%token <number> KATANA_CSS_LH
%token <number> KATANA_CSS_IC
%token <number> KATANA_CSS_Q
%token <number> KATANA_CSS_X
%token <string> KATANA_CSS_URI
%token <string> KATANA_CSS_FUNCTION
%token <string> KATANA_CSS_ANYFUNCTION
%token <string> KATANA_CSS_ISFUNCTION
%token <string> KATANA_CSS_WHEREFUNCTION
%token <string> KATANA_CSS_CUEFUNCTION
%token <string> KATANA_CSS_NOTFUNCTION
%token <string> KATANA_CSS_HASFUNCTION
%token <string> KATANA_CSS_CALCFUNCTION
%token <string> KATANA_CSS_MATHFUNCTION
%token <string> KATANA_CSS_VARFUNCTION
%token <string> KATANA_CSS_IFFUNCTION
%token <string> KATANA_CSS_HOSTFUNCTION
%token <string> KATANA_CSS_HOSTCONTEXTFUNCTION
%token <string> KATANA_CSS_UNICODERANGE

%type <attributeMatchType> attr_match_type maybe_attr_match_type
%type <boolean> keyframes_rule_start declaration_list decl_list declaration prio
%type <character> operator calc_func_operator
%type <integer> maybe_unary_operator unary_operator match
%type <keyframe> keyframe_rule
%type <keyframeRuleList> keyframes_rule keyframe_rule_list
%type <location> error_location
%type <mediaList> maybe_media_list media_list mq_list
%type <mediaQuery> valid_media_query media_query
%type <mediaQueryExp> media_query_exp media_in_parens
%type <mediaQueryExpList> maybe_and_media_query_exp_list media_and_list media_or_list media_condition
%type <mediaQueryRestrictor> maybe_media_restrictor
%type <relation> combinator
%type <rule> valid_rule rule block_valid_rule block_rule import namespace media supports layer keyframes font_face ruleset nested_ruleset nested_at_rule unknown_at_rule at_rule
%type <ruleList> block_rule_body block_rule_list
%type <selector> selector simple_selector relative_selector nested_simple_selector nested_selector specifier_list specifier class attrib pseudo
%type <selectorList> selector_list relative_selector_list nested_selector_list
%type <string> maybe_ns_prefix string_or_uri medium keyframe_name layer_name media_range_op supports_condition supports_negation supports_conjunction supports_disjunction supports_condition_in_parens supports_declaration_condition namespace_selector element_name attr_name ident_or_string property function_token
%type <stringList> layer_name_list_rest
%type <value> key track_names_list term single_decl_term unary_term function calc_func_term calc_function
%type <valueList> maybe_media_value key_list ident_list expr single_decl_expr calc_func_paren_expr calc_func_expr

%type <string> any_ident
%type <string> std_property
%type <string> import_layer_clause
%type <string> import_supports_clause
%type <string> import_supports_arg
%type <string> import_supports_condition
%type <string> import_supports_not_condition
%type <string> import_supports_and_condition
%type <string> import_supports_or_condition
%type <string> import_supports_in_parens
%type <string> container_name_opt
%type <string> container_condition
%type <string> container_query_item
%type <string> container_query_list
%type <string> container_query_rest
%type <string> container_not_condition
%type <string> container_and_condition
%type <string> container_or_condition
%type <string> container_in_parens
%type <string> container_style_query
%type <string> container_style_not_query
%type <string> container_style_and_query
%type <string> container_style_or_query
%type <string> container_style_in_parens
%type <string> container_style_declaration
%type <string> page_selector_list
%type <string> page_selector
%type <string> page_pseudo_list
%type <string> page_pseudo
%type <string> font_feature_ident_family
%type <string> font_feature_family
%type <string> lang_arg_list
%type <string> lang_arg
%type <rule> container
%type <rule> scope
%type <rule> property_rule
%type <rule> starting_style
%type <rule> page
%type <rule> page_margin_rule
%type <rule> counter_style
%type <rule> position_try
%type <rule> view_transition
%type <rule> font_palette_values
%type <rule> font_feature_values
%type <rule> font_feature_block
%type <rule> nested_media
%type <rule> nested_supports
%type <rule> nested_layer
%type <rule> nested_container
%type <rule> nested_scope
%type <rule> nested_starting_style
%type <selectorList> scope_root_opt
%type <selectorList> scope_limit_opt
%type <ruleList> font_feature_body
%type <stringList> font_feature_family_list
%type <valueList> custom_expr_opt
%type <valueList> custom_expr
%type <valueList> custom_paren_expr
%type <valueList> custom_bracket_expr
%type <valueList> custom_brace_expr
%type <valueList> custom_brace_items
%type <valueList> media_range_value
%type <valueList> calc_func_arg_list
%type <valueList> bracket_line_names
%type <value> custom_term
%type <value> custom_brace_term
%type <value> unsigned_term
%type <value> custom_atom
%type <value> var_function
%type <value> if_function
%type <value> bracket_line_name_list
%type <value> media_range_atom
%type <selector> forgiving_selector_item
%type <selector> forgiving_relative_selector_item
%type <selectorList> forgiving_selector_list
%type <selectorList> forgiving_relative_selector_list

%%

stylesheet:
    maybe_charset maybe_sgml rule_list
  | katana_internal_decls
  | katana_internal_decl
  | katana_internal_rule
  | katana_internal_selector
  | katana_internal_value
  | katana_internal_medialist
  | katana_internal_keyframe_rule
  | katana_internal_keyframe_key_list
  ;

katana_internal_rule:
    KATANA_INTERNAL_RULE_SYM maybe_sgml valid_rule maybe_space TOKEN_EOF { katana_parse_internal_rule(parser, $3); }
  ;

katana_internal_keyframe_rule:
    KATANA_INTERNAL_KEYFRAME_RULE_SYM maybe_space keyframe_rule maybe_space TOKEN_EOF { katana_parse_internal_keyframe_rule(parser, $3); }
  ;

katana_internal_keyframe_key_list:
    KATANA_INTERNAL_KEYFRAME_KEY_LIST_SYM maybe_space key_list TOKEN_EOF { katana_parse_internal_keyframe_key_list(parser, $3); }
  ;

at_rule:
    media
  | font_face
  | keyframes
  | page
  | container
  | scope
  | property_rule
  | starting_style
  | counter_style
  | position_try
  | view_transition
  | font_palette_values
  | font_feature_values
  | namespace
  | import
  | supports
  | layer
  | unknown_at_rule
  ;

internal_decl_item:
    ';' maybe_space
  | declaration ';' maybe_space {
        katana_flush_internal_declarations(parser);
    }
  | at_rule maybe_space {
        if ($1)
            katana_add_rule(parser, $1);
    }
  ;

internal_decl_list:
    /* empty */
  | internal_decl_list internal_decl_item
  ;

katana_internal_decls:
    KATANA_INTERNAL_DECLS_SYM maybe_space_before_declaration internal_decl_list TOKEN_EOF {

        /* can be empty */
        katana_parse_internal_declaration_list(parser, true);

    }
  | KATANA_INTERNAL_DECLS_SYM maybe_space_before_declaration internal_decl_list declaration TOKEN_EOF {

        katana_flush_internal_declarations(parser);
        katana_parse_internal_declaration_list(parser, $4);

    }
  ;

single_decl_term:
    term
  | ';' maybe_space { $$ = katana_new_operator_value(parser, ';'); }
  | ':' maybe_space { $$ = katana_new_operator_value(parser, ':'); }
  ;

single_decl_expr:
    single_decl_term {
        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, $1, $$);
    }
  | single_decl_expr operator single_decl_term {
        $$ = $1;
        katana_value_list_add(parser, katana_new_operator_value(parser, $2), $$);
        katana_value_list_add(parser, $3, $$);
    }
  | single_decl_expr single_decl_term {
        $$ = $1;
        katana_value_list_add(parser, $2, $$);
    }
  ;

katana_internal_decl:
    KATANA_INTERNAL_DECL_SYM maybe_space_before_declaration property ':' maybe_space single_decl_expr TOKEN_EOF {
        bool ok = katana_new_declaration(parser, &$3, false, $6);
        katana_parse_internal_declaration(parser, ok);
    }
  | KATANA_INTERNAL_DECL_SYM maybe_space_before_declaration property ':' maybe_space TOKEN_EOF {
        bool ok = katana_new_declaration(parser, &$3, false, katana_new_value_list(parser));
        katana_parse_internal_declaration(parser, ok);
    }
  ;

katana_internal_value:
    KATANA_INTERNAL_VALUE_SYM maybe_space expr TOKEN_EOF { katana_parse_internal_value(parser, $3); }
  ;

katana_internal_medialist:
    KATANA_INTERNAL_MEDIALIST_SYM maybe_space location_label maybe_media_list TOKEN_EOF { katana_parse_internal_media_list(parser, $4); }
  ;

katana_internal_selector:
    KATANA_INTERNAL_SELECTOR_SYM maybe_space selector_list TOKEN_EOF { katana_parse_internal_selector(parser, $3); }
  ;

space:
    KATANA_CSS_WHITESPACE
  | space KATANA_CSS_WHITESPACE
  ;

maybe_space:
    /* empty */
  | space
  ;

maybe_sgml:
    /* empty */
  | maybe_sgml KATANA_CSS_SGML_CD
  | maybe_sgml KATANA_CSS_WHITESPACE
  ;

maybe_sgml_cd:
    /* empty */
  | maybe_sgml_cd KATANA_CSS_SGML_CD maybe_space
  ;

closing_brace:
    '}'
  | TOKEN_EOF
  ;

closing_parenthesis:
    ')'
  | TOKEN_EOF
  ;

closing_square_bracket:
    ']'
  | TOKEN_EOF
  ;

semi_or_eof:
    ';'
  | TOKEN_EOF
  ;

maybe_charset:
    /* empty */
  | KATANA_CSS_CHARSET_SYM maybe_space KATANA_CSS_STRING maybe_space semi_or_eof {

        /* create a charset rule and push to stylesheet rules */
        katana_set_charset(parser, &$3);
    
    }
  | KATANA_CSS_CHARSET_SYM at_rule_recovery
  ;

rule_list:
    /* empty */
  | rule_list rule maybe_sgml {

        if ($2)
            katana_add_rule(parser, $2);
    
    }
  ;

valid_rule:
    ruleset
  | media
  | font_face
  | keyframes
  | page
  | container
  | scope
  | property_rule
  | starting_style
  | counter_style
  | position_try
  | view_transition
  | font_palette_values
  | font_feature_values
  | namespace
  | import
  | supports
  | layer
  | unknown_at_rule
  ;

before_rule:
    /* empty */
  ;

rule:
    before_rule valid_rule {

        $$ = $2;
        // parser->m_hadSyntacticallyValidCSSRule = true;
    
    }
  | before_rule invalid_rule {

        $$ = 0;
    
    }
  ;

block_rule_body:
    block_rule_list
  | block_rule_list block_rule_recovery
  ;

block_rule_list:
    /* empty */ { $$ = 0; }
  | block_rule_list block_rule maybe_sgml { $$ = katana_rule_list_add(parser, $2, $1); }
  ;

block_rule_recovery:
    before_rule invalid_rule_header
  ;

block_valid_rule:
    ruleset
  | font_face
  | media
  | keyframes
  | page
  | container
  | scope
  | property_rule
  | starting_style
  | counter_style
  | position_try
  | view_transition
  | font_palette_values
  | font_feature_values
  | supports
  | layer
  | namespace
  | unknown_at_rule
  ;

block_rule:
    before_rule block_valid_rule {

        $$ = $2;
    
    }
  | before_rule invalid_rule {

        $$ = 0;
    
    }
  ;

before_import_rule:
    /* empty */
  ;

import_rule_start:
    before_import_rule KATANA_CSS_IMPORT_SYM maybe_space
  ;

any_ident:
    KATANA_CSS_IDENT
  | KATANA_CSS_CUSTOM_IDENT
  ;

import_layer_clause:
    /* empty */ { $$.data = nullptr; $$.length = 0; $$.capacity = 0; }
  | KATANA_CSS_IMPORT_LAYER maybe_space { $$.data = ""; $$.length = 0; $$.capacity = 0; }
  | KATANA_CSS_IMPORT_LAYER_FUNC maybe_space layer_name maybe_space ')' maybe_space { $$ = $3; }
  ;

import_supports_arg:
    any_ident maybe_space ':' maybe_space expr prio {
        $$ = katana_container_style_prop_to_string(parser, &$1, $5, $6);
    }
  | import_supports_condition { $$ = $1; }
  ;

import_supports_condition:
    import_supports_not_condition
  | import_supports_and_condition
  | import_supports_or_condition
  | import_supports_in_parens
  ;

import_supports_not_condition:
    KATANA_CSS_MEDIA_NOT maybe_space import_supports_in_parens { $$ = katana_wrap_string(parser, "not ", &$3, ""); }
  | KATANA_CSS_SUPPORTS_NOT maybe_space import_supports_in_parens { $$ = katana_wrap_string(parser, "not ", &$3, ""); }
  ;

import_supports_and_condition:
    import_supports_in_parens KATANA_CSS_MEDIA_AND maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " and ", &$4); }
  | import_supports_in_parens KATANA_CSS_SUPPORTS_AND maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " and ", &$4); }
  | import_supports_and_condition KATANA_CSS_MEDIA_AND maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " and ", &$4); }
  | import_supports_and_condition KATANA_CSS_SUPPORTS_AND maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " and ", &$4); }
  ;

import_supports_or_condition:
    import_supports_in_parens KATANA_CSS_MEDIA_OR maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " or ", &$4); }
  | import_supports_in_parens KATANA_CSS_SUPPORTS_OR maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " or ", &$4); }
  | import_supports_or_condition KATANA_CSS_MEDIA_OR maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " or ", &$4); }
  | import_supports_or_condition KATANA_CSS_SUPPORTS_OR maybe_space import_supports_in_parens { $$ = katana_concat_strings3(parser, &$1, " or ", &$4); }
  ;

import_supports_in_parens:
    '(' maybe_space import_supports_condition ')' maybe_space { $$ = katana_wrap_string(parser, "(", &$3, ")"); }
  | '(' maybe_space any_ident maybe_space ':' maybe_space expr prio ')' maybe_space {
        $$ = katana_supports_decl_to_string(parser, &$3, $7, $8);
    }
  | KATANA_CSS_SUPPORTS_SELECTOR maybe_space selector_list ')' maybe_space {
        $$ = katana_supports_selector_to_string(parser, &$1, $3);
    }
  | KATANA_CSS_SUPPORTS_FONT_TECH maybe_space any_ident maybe_space ')' maybe_space {
        $$ = katana_supports_func_arg_to_string(parser, &$1, &$3, false);
    }
  | KATANA_CSS_SUPPORTS_FONT_FORMAT maybe_space any_ident maybe_space ')' maybe_space {
        $$ = katana_supports_func_arg_to_string(parser, &$1, &$3, false);
    }
  | KATANA_CSS_SUPPORTS_FONT_FORMAT maybe_space KATANA_CSS_STRING maybe_space ')' maybe_space {
        $$ = katana_supports_func_arg_to_string(parser, &$1, &$3, true);
    }
  | KATANA_CSS_FUNCTION maybe_space custom_expr_opt closing_parenthesis maybe_space {
        $$ = katana_general_func_to_string(parser, &$1, $3);
    }
  ;

import_supports_clause:
    /* empty */ { $$.data = nullptr; $$.length = 0; $$.capacity = 0; }
  | KATANA_CSS_IMPORT_SUPPORTS maybe_space import_supports_arg ')' maybe_space { $$ = $3; }
  ;

import:
    import_rule_start string_or_uri maybe_space location_label import_layer_clause import_supports_clause maybe_media_list semi_or_eof { $$ = katana_new_import_rule(parser, &$2, &$5, &$6, $7); }
  | import_rule_start string_or_uri maybe_space location_label import_layer_clause import_supports_clause maybe_media_list invalid_block { $$ = 0; }
  ;

namespace:
    KATANA_CSS_NAMESPACE_SYM maybe_space maybe_ns_prefix string_or_uri maybe_space semi_or_eof {
        $$ = katana_new_namespace_rule(parser, &$3, &$4);
    }
  ;

maybe_ns_prefix:
    /* empty */ { $$ = (KatanaParserString){nullptr, 0, 0}; }
  | KATANA_CSS_IDENT maybe_space
  ;

string_or_uri:
    KATANA_CSS_STRING
  | KATANA_CSS_URI
  ;

maybe_media_value:
    /* empty */ { $$ = 0; }
  | ':' maybe_space expr { $$ = $3; }
  ;

media_range_op:
    '<' maybe_space { $$ = (KatanaParserString){"<", 1, 0}; }
  | '>' maybe_space { $$ = (KatanaParserString){">", 1, 0}; }
  | KATANA_CSS_MEDIA_LE maybe_space { $$ = (KatanaParserString){"<=", 2, 0}; }
  | KATANA_CSS_MEDIA_GE maybe_space { $$ = (KatanaParserString){">=", 2, 0}; }
  | '=' maybe_space { $$ = (KatanaParserString){"=", 1, 0}; }
  ;

media_range_atom:
    unary_term maybe_space { $$ = $1; }
  | unary_operator unary_term maybe_space {
        $$ = $2;
        katana_value_set_sign(parser, $$, $1);
    }
  | calc_function maybe_space { $$ = $1; }
  ;

media_range_value:
    media_range_atom {
        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, $1, $$);
    }
  | media_range_value '/' maybe_space media_range_atom {
        $$ = $1;
        katana_value_list_add(parser, katana_new_operator_value(parser, '/'), $$);
        katana_value_list_add(parser, $4, $$);
    }
  ;

media_query_exp:
    '(' maybe_space KATANA_CSS_IDENT maybe_space maybe_media_value closing_parenthesis {

        katana_string_to_lowercase(parser, &$3);
        $$ = katana_new_media_query_exp(parser, &$3, $5);
        if (!$$)
            YYERROR;

    }
  | '(' maybe_space KATANA_CSS_IDENT maybe_space media_range_op media_range_value closing_parenthesis {

        katana_string_to_lowercase(parser, &$3);
        KatanaParserString raw = katana_media_range_right_to_string(parser, &$3, &$5, $6);
        $$ = katana_new_media_query_range_exp(parser, &$3, $6, &raw);
        if (!$$)
            YYERROR;

    }
  | '(' maybe_space KATANA_CSS_IDENT maybe_space media_range_op KATANA_CSS_IDENT maybe_space closing_parenthesis {

        katana_string_to_lowercase(parser, &$3);
        KatanaArray *vals = katana_new_value_list(parser);
        katana_value_list_add(parser, katana_new_ident_value(parser, &$6), vals);
        KatanaParserString raw = katana_media_range_right_to_string(parser, &$3, &$5, vals);
        $$ = katana_new_media_query_range_exp(parser, &$3, vals, &raw);
        if (!$$)
            YYERROR;

    }
  | '(' maybe_space media_range_value media_range_op KATANA_CSS_IDENT maybe_space closing_parenthesis {

        katana_string_to_lowercase(parser, &$5);
        KatanaParserString raw = katana_media_range_left_to_string(parser, $3, &$4, &$5);
        $$ = katana_new_media_query_range_exp(parser, &$5, $3, &raw);
        if (!$$)
            YYERROR;

    }
  | '(' maybe_space media_range_value media_range_op KATANA_CSS_IDENT maybe_space media_range_op media_range_value closing_parenthesis {

        katana_string_to_lowercase(parser, &$5);
        KatanaParserString raw = katana_media_range_between_to_string(parser, $3, &$4, &$5, &$7, $8);
        KatanaArray *vals = katana_new_value_list(parser);
        for (unsigned i = 0; i < $3->length; ++i)
            katana_value_list_add(parser, $3->data[i], vals);
        for (unsigned i = 0; i < $8->length; ++i)
            katana_value_list_add(parser, $8->data[i], vals);
        $$ = katana_new_media_query_range_exp(parser, &$5, vals, &raw);
        if (!$$)
            YYERROR;

    }
  | '(' error error_recovery closing_parenthesis { YYERROR; }
  ;

media_in_parens:
    media_query_exp maybe_space { $$ = $1; }
  | '(' maybe_space media_condition closing_parenthesis maybe_space {
        $$ = katana_new_media_query_paren_exp(parser, $3, false);
    }
  | '(' maybe_space KATANA_CSS_MEDIA_NOT maybe_space media_in_parens closing_parenthesis maybe_space {
        KatanaArray *exps = katana_new_media_query_exp_list(parser);
        katana_media_query_exp_list_add(parser, $5, exps);
        $$ = katana_new_media_query_paren_exp(parser, exps, true);
    }
  | KATANA_CSS_FUNCTION maybe_space custom_expr_opt closing_parenthesis maybe_space {
        KatanaParserString raw = katana_general_func_to_string(parser, &$1, $3);
        $$ = katana_new_media_query_range_exp(parser, &$1, $3, &raw);
        if (!$$)
            YYERROR;
    }
  ;

media_and_list:
    media_in_parens {
        $$ = katana_new_media_query_exp_list(parser);
        katana_media_query_exp_list_add(parser, $1, $$);
    }
  | media_and_list KATANA_CSS_MEDIA_AND maybe_space media_in_parens {
        $$ = $1;
        katana_media_query_exp_list_add(parser, $4, $$);
    }
  ;

media_or_list:
    media_in_parens KATANA_CSS_MEDIA_OR maybe_space media_in_parens {
        $$ = katana_new_media_query_exp_list(parser);
        katana_media_query_exp_list_add(parser, $1, $$);
        $4->is_or = true;
        katana_media_query_exp_list_add(parser, $4, $$);
    }
  | media_or_list KATANA_CSS_MEDIA_OR maybe_space media_in_parens {
        $$ = $1;
        $4->is_or = true;
        katana_media_query_exp_list_add(parser, $4, $$);
    }
  ;

media_condition:
    media_and_list
  | media_or_list
  ;

maybe_and_media_query_exp_list:
    maybe_space { $$ = katana_new_media_query_exp_list(parser); }
  | maybe_space KATANA_CSS_MEDIA_AND maybe_space media_and_list { $$ = $4; }
  ;

maybe_media_restrictor:
    /* empty */ { $$ = KatanaMediaQueryRestrictorNone; }
  | KATANA_CSS_MEDIA_ONLY maybe_space { $$ = KatanaMediaQueryRestrictorOnly; }
  | KATANA_CSS_MEDIA_NOT maybe_space { $$ = KatanaMediaQueryRestrictorNot; }
  ;

valid_media_query:
    media_condition { $$ = katana_new_media_query(parser, KatanaMediaQueryRestrictorNone, NULL, $1); }
  | KATANA_CSS_MEDIA_NOT maybe_space media_condition { $$ = katana_new_media_query(parser, KatanaMediaQueryRestrictorNot, NULL, $3); }
  | maybe_media_restrictor medium maybe_and_media_query_exp_list {

        katana_string_to_lowercase(parser, &$2);
        $$ = katana_new_media_query(parser, $1, &$2, $3);

    }
  ;

media_query:
    valid_media_query
  | valid_media_query error error_location rule_error_recovery {

        katana_parser_report_error(parser, $3, "parser->lastLocationLabel(), InvalidMediaQueryCSSError");
        $$ = katana_new_media_query(parser, KatanaMediaQueryRestrictorNot, NULL, NULL);
    
    }
  | error error_location rule_error_recovery {

        katana_parser_report_error(parser, $2, "parser->lastLocationLabel(), InvalidMediaQueryCSSError");
        $$ = katana_new_media_query(parser, KatanaMediaQueryRestrictorNot, NULL, NULL);
    
    }
  ;

maybe_media_list:
    /* empty */ { $$ = katana_new_media_list(parser); }
  | media_list
  ;

media_list:
    media_query {

        $$ = katana_new_media_list(parser);
        katana_media_list_add(parser, $1, $$);
    
    }
  | mq_list media_query {

        $$ = $1;
        katana_media_list_add(parser, $2, $$);
    
    }
  | mq_list {

        $$ = $1;
        // $$->addMediaQuery(parser->sinkFloatingMediaQuery(parser->createFloatingNotAllQuery()));
        katana_parser_log(parser, "createFloatingNotAllQuery");
    
    }
  ;

mq_list:
    media_query ',' maybe_space location_label {

        $$ = katana_new_media_list(parser);
        katana_media_list_add(parser, $1, $$);
    
    }
  | mq_list media_query ',' maybe_space location_label {

        $$ = $1;
        katana_media_list_add(parser, $2, $$);
    
    }
  ;

at_rule_body_start:
    /* empty */
  ;

before_media_rule:
    /* empty */
  ;

at_rule_header_end_maybe_space:
    maybe_space
  ;

media_rule_start:
    before_media_rule KATANA_CSS_MEDIA_SYM maybe_space
  ;

media:
    media_rule_start maybe_media_list '{' at_rule_header_end at_rule_body_start maybe_space block_rule_body closing_brace { $$ = katana_new_media_rule(parser, $2, $7); }
  ;

medium:
    KATANA_CSS_IDENT
  ;

layer_name:
    KATANA_CSS_IDENT
  | layer_name '.' KATANA_CSS_IDENT {
        $$ = katana_concat_strings3(parser, &$1, ".", &$3);
    }
  ;

layer_name_list_rest:
    ',' maybe_space layer_name maybe_space {
        $$ = katana_new_array(parser);
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$3), $$);
    }
  | layer_name_list_rest ',' maybe_space layer_name maybe_space {
        $$ = $1;
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$4), $$);
    }
  ;

layer:
    KATANA_CSS_LAYER_SYM maybe_space layer_name maybe_space semi_or_eof {
        KatanaArray *names = katana_new_array(parser);
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$3), names);
        $$ = katana_new_layer_rule(parser, names, NULL);
    }
  | KATANA_CSS_LAYER_SYM maybe_space layer_name maybe_space layer_name_list_rest semi_or_eof {
        KatanaArray *names = katana_new_array(parser);
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$3), names);
        for (size_t i = 0; i < $5->length; ++i)
            katana_array_add(parser, $5->data[i], names);
        $$ = katana_new_layer_rule(parser, names, NULL);
    }
  | KATANA_CSS_LAYER_SYM maybe_space layer_name maybe_space '{' at_rule_body_start maybe_space block_rule_body closing_brace {
        KatanaArray *names = katana_new_array(parser);
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$3), names);
        $$ = katana_new_layer_rule(parser, names, $8);
    }
  | KATANA_CSS_LAYER_SYM maybe_space '{' at_rule_body_start maybe_space block_rule_body closing_brace {
        $$ = katana_new_layer_rule(parser, NULL, $6);
    }
  ;

supports:
    before_supports_rule KATANA_CSS_SUPPORTS_SYM maybe_space supports_condition at_supports_rule_header_end '{' at_rule_body_start maybe_space block_rule_body closing_brace {

        $$ = katana_new_supports_rule(parser, &$4, $9);

    }
  ;

before_supports_rule:
    /* empty */ {
    }
  ;

at_supports_rule_header_end:
    /* empty */ {
    }
  ;

supports_condition:
    supports_condition_in_parens
  | supports_negation
  | supports_conjunction
  | supports_disjunction
  ;

supports_negation:
    KATANA_CSS_SUPPORTS_NOT maybe_space supports_condition_in_parens {
        $$ = katana_wrap_string(parser, "not ", &$3, "");
    }
  ;

supports_conjunction:
    supports_condition_in_parens KATANA_CSS_SUPPORTS_AND maybe_space supports_condition_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " and ", &$4);
    }
  | supports_conjunction KATANA_CSS_SUPPORTS_AND maybe_space supports_condition_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " and ", &$4);
    }
  ;

supports_disjunction:
    supports_condition_in_parens KATANA_CSS_SUPPORTS_OR maybe_space supports_condition_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " or ", &$4);
    }
  | supports_disjunction KATANA_CSS_SUPPORTS_OR maybe_space supports_condition_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " or ", &$4);
    }
  ;

supports_condition_in_parens:
    '(' maybe_space supports_condition closing_parenthesis maybe_space {
        $$ = katana_wrap_string(parser, "(", &$3, ")");
    }
  | supports_declaration_condition
  | KATANA_CSS_SUPPORTS_SELECTOR maybe_space selector_list closing_parenthesis maybe_space {
        $$ = katana_supports_selector_to_string(parser, &$1, $3);
    }
  | KATANA_CSS_SUPPORTS_FONT_TECH maybe_space any_ident maybe_space closing_parenthesis maybe_space {
        $$ = katana_supports_func_arg_to_string(parser, &$1, &$3, false);
    }
  | KATANA_CSS_SUPPORTS_FONT_FORMAT maybe_space any_ident maybe_space closing_parenthesis maybe_space {
        $$ = katana_supports_func_arg_to_string(parser, &$1, &$3, false);
    }
  | KATANA_CSS_SUPPORTS_FONT_FORMAT maybe_space KATANA_CSS_STRING maybe_space closing_parenthesis maybe_space {
        $$ = katana_supports_func_arg_to_string(parser, &$1, &$3, true);
    }
  | KATANA_CSS_FUNCTION maybe_space custom_expr_opt closing_parenthesis maybe_space {
        $$ = katana_general_func_to_string(parser, &$1, $3);
    }
  | KATANA_CSS_SUPPORTS_SELECTOR selector_recovery closing_parenthesis maybe_space {
        $$ = (KatanaParserString){0};
    }
  | '(' error error_location error_recovery closing_parenthesis maybe_space {
        $$ = (KatanaParserString){0};
    }
  ;

supports_declaration_condition:
    '(' maybe_space any_ident maybe_space ':' maybe_space expr prio closing_parenthesis maybe_space {
        $$ = katana_supports_decl_to_string(parser, &$3, $7, $8);
    }
  | '(' maybe_space any_ident maybe_space ':' maybe_space error error_recovery closing_parenthesis maybe_space {
        $$ = (KatanaParserString){0};
    }
  ;

before_keyframes_rule:
    /* empty */
  ;

keyframes_rule_start:
    before_keyframes_rule KATANA_CSS_KEYFRAMES_SYM maybe_space { $$ = false; }
  ;

keyframes:
    keyframes_rule_start keyframe_name at_rule_header_end_maybe_space '{' at_rule_body_start maybe_space location_label keyframes_rule closing_brace { $$ = katana_new_keyframes_rule(parser, &$2, $8, $1); }
  ;

keyframe_name:
    KATANA_CSS_IDENT
  | KATANA_CSS_STRING
  ;

keyframes_rule:
    keyframe_rule_list
  | keyframe_rule_list keyframes_error_recovery {

        katana_parser_reset_declarations(parser);
    
    }
  ;

keyframe_rule_list:
    /* empty */ {

        $$ = katana_new_Keyframe_list(parser);
    
    }
  | keyframe_rule_list keyframe_rule maybe_space location_label {

        $$ = $1;
        katana_keyframe_rule_list_add(parser, $2, $$);
    
    }
  | keyframe_rule_list keyframes_error_recovery invalid_block maybe_space location_label {

        katana_parser_reset_declarations(parser);
    
    }
  ;

keyframe_rule:
    key_list '{' before_style_body maybe_space declaration_list closing_brace { $$ = katana_new_keyframe(parser, $1); }
  ;

key_list:
    key {

        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, $1, $$);
    
    }
  | key_list ',' maybe_space key {

        $$ = $1;
        katana_value_list_add(parser, $4, $$);
    
    }
  ;

key:
    maybe_unary_operator KATANA_CSS_PERCENTAGE maybe_space { $$ = katana_new_number_value(parser, $1, &$2, KATANA_VALUE_PERCENTAGE); }
  | KATANA_CSS_IDENT maybe_space {

        if ($1.length == 4 && katana_ascii_strncasecmp($1.data, "from", 4) == 0) {
            KatanaParserNumber number;
            number.val = 0;
            number.raw = (KatanaParserString){"from", 4, 0};
            $$ = katana_new_number_value(parser, 1, &number, KATANA_VALUE_NUMBER);
        }
        else if ($1.length == 2 && katana_ascii_strncasecmp($1.data, "to", 2) == 0) {
            KatanaParserNumber number;
            number.val = 100;
            number.raw = (KatanaParserString){"to", 2, 0};
            $$ = katana_new_number_value(parser, 1, &number, KATANA_VALUE_NUMBER);
        }
        else {
            YYERROR;
        }
    
    }
  | KATANA_CSS_NESTED_IDENT maybe_space {

        if ($1.length == 4 && katana_ascii_strncasecmp($1.data, "from", 4) == 0) {
            KatanaParserNumber number;
            number.val = 0;
            number.raw = (KatanaParserString){"from", 4, 0};
            $$ = katana_new_number_value(parser, 1, &number, KATANA_VALUE_NUMBER);
        }
        else if ($1.length == 2 && katana_ascii_strncasecmp($1.data, "to", 2) == 0) {
            KatanaParserNumber number;
            number.val = 100;
            number.raw = (KatanaParserString){"to", 2, 0};
            $$ = katana_new_number_value(parser, 1, &number, KATANA_VALUE_NUMBER);
        }
        else {
            YYERROR;
        }

    }
  | KATANA_CSS_IDENT space maybe_unary_operator KATANA_CSS_PERCENTAGE maybe_space {
        $$ = katana_new_keyframe_timeline_value(parser, &$1, $3, &$4);
    }
  | KATANA_CSS_NESTED_IDENT space maybe_unary_operator KATANA_CSS_PERCENTAGE maybe_space {
        $$ = katana_new_keyframe_timeline_value(parser, &$1, $3, &$4);
    }
  ;

keyframes_error_recovery:
    error rule_error_recovery {

        // katana_parser_report_error(parser, parser->lastLocationLabel(), InvalidKeyframeSelectorCSSError);
        katana_parser_reset_declarations(parser);
        katana_parser_report_error(parser, katana_parser_current_location(parser, &yylloc), "InvalidKeyframeSelectorCSSError");
    
    }
  ;

before_font_face_rule:
    /* empty */
  ;

font_face:
    before_font_face_rule KATANA_CSS_FONT_FACE_SYM at_rule_header_end_maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace { $$ = katana_new_font_face(parser); }
  ;

container_name_opt:
    /* empty */ { $$.data = nullptr; $$.length = 0; $$.capacity = 0; }
  | KATANA_CSS_IDENT maybe_space { $$ = $1; }
  ;

container_condition:
    container_not_condition
  | container_and_condition
  | container_or_condition
  | container_in_parens
  ;

container_not_condition:
    KATANA_CSS_MEDIA_NOT maybe_space container_in_parens {
        $$ = katana_wrap_string(parser, "not ", &$3, "");
    }
  ;

container_and_condition:
    container_in_parens KATANA_CSS_MEDIA_AND maybe_space container_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " and ", &$4);
    }
  | container_and_condition KATANA_CSS_MEDIA_AND maybe_space container_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " and ", &$4);
    }
  ;

container_or_condition:
    container_in_parens KATANA_CSS_MEDIA_OR maybe_space container_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " or ", &$4);
    }
  | container_or_condition KATANA_CSS_MEDIA_OR maybe_space container_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " or ", &$4);
    }
  ;

container_in_parens:
    '(' maybe_space container_condition ')' maybe_space {
        $$ = katana_wrap_string(parser, "(", &$3, ")");
    }
  | media_query_exp maybe_space {
        $$ = katana_media_query_exp_to_string(parser, $1);
    }
  | KATANA_CSS_CONTAINER_STYLE maybe_space container_style_query ')' maybe_space {
        $$ = katana_container_style_to_string(parser, &$1, &$3);
    }
  | KATANA_CSS_FUNCTION maybe_space custom_expr_opt closing_parenthesis maybe_space {
        $$ = katana_general_func_to_string(parser, &$1, $3);
    }
  ;

container_style_query:
    container_style_declaration
  | container_style_not_query
  | container_style_and_query
  | container_style_or_query
  | container_style_in_parens
  ;

container_style_not_query:
    KATANA_CSS_MEDIA_NOT maybe_space container_style_in_parens {
        $$ = katana_wrap_string(parser, "not ", &$3, "");
    }
  ;

container_style_and_query:
    container_style_in_parens KATANA_CSS_MEDIA_AND maybe_space container_style_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " and ", &$4);
    }
  | container_style_and_query KATANA_CSS_MEDIA_AND maybe_space container_style_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " and ", &$4);
    }
  ;

container_style_or_query:
    container_style_in_parens KATANA_CSS_MEDIA_OR maybe_space container_style_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " or ", &$4);
    }
  | container_style_or_query KATANA_CSS_MEDIA_OR maybe_space container_style_in_parens {
        $$ = katana_concat_strings3(parser, &$1, " or ", &$4);
    }
  ;

container_style_in_parens:
    '(' maybe_space container_style_query ')' maybe_space {
        $$ = katana_wrap_string(parser, "(", &$3, ")");
    }
  ;

container_style_declaration:
    KATANA_CSS_IDENT maybe_space ':' maybe_space expr prio {
        $$ = katana_container_style_prop_to_string(parser, &$1, $5, $6);
    }
  | KATANA_CSS_CUSTOM_IDENT maybe_space {
        $$ = katana_container_style_prop_to_string(parser, &$1, nullptr, false);
    }
  | KATANA_CSS_CUSTOM_IDENT maybe_space ':' maybe_space custom_expr prio {
        $$ = katana_container_style_prop_to_string(parser, &$1, $5, $6);
    }
  | KATANA_CSS_CUSTOM_IDENT maybe_space ':' maybe_space prio {
        KatanaArray *empty_values = katana_new_value_list(parser);
        $$ = katana_container_style_prop_to_string(parser, &$1, empty_values, $5);
    }
  ;

container_query_item:
    container_name_opt container_condition {
        if ($1.data != nullptr && $1.length > 0)
            $$ = katana_concat_strings3(parser, &$1, " ", &$2);
        else
            $$ = $2;
    }
  ;

container_query_list:
    container_query_item { $$ = $1; }
  | container_query_list ',' maybe_space container_query_item {
        $$ = katana_concat_strings3(parser, &$1, ", ", &$4);
    }
  ;

container_query_rest:
    /* empty */ { $$.data = nullptr; $$.length = 0; $$.capacity = 0; }
  | ',' maybe_space container_query_list { $$ = $3; }
  ;

container:
    KATANA_CSS_CONTAINER_SYM maybe_space container_name_opt container_condition container_query_rest '{' at_rule_header_end at_rule_body_start maybe_space block_rule_body closing_brace {
        if ($5.data != nullptr && $5.length > 0) {
            KatanaParserString first = ($3.data != nullptr && $3.length > 0)
                ? katana_concat_strings3(parser, &$3, " ", &$4)
                : $4;
            KatanaParserString combined = katana_concat_strings3(parser, &first, ", ", &$5);
            KatanaParserString empty = {nullptr, 0, 0};
            $$ = katana_new_container_rule(parser, &empty, &combined, $10);
        } else {
            $$ = katana_new_container_rule(parser, &$3, &$4, $10);
        }
    }
  ;

scope_root_opt:
    /* empty */ { $$ = nullptr; }
  | '(' maybe_space forgiving_selector_list ')' maybe_space { $$ = $3; }
  ;

scope_limit_opt:
    /* empty */ { $$ = nullptr; }
  | KATANA_CSS_IDENT maybe_space '(' maybe_space forgiving_relative_selector_list ')' maybe_space {
        if ($1.length != 2 || katana_ascii_strncasecmp($1.data, "to", 2) != 0)
            YYERROR;
        $$ = $5;
    }
  ;

scope:
    KATANA_CSS_SCOPE_SYM maybe_space scope_root_opt scope_limit_opt '{' at_rule_header_end at_rule_body_start maybe_space block_rule_body closing_brace {
        $$ = katana_new_scope_rule(parser, $3, $4, $9);
    }
  ;

property_rule:
    KATANA_CSS_PROPERTY_SYM maybe_space KATANA_CSS_CUSTOM_IDENT maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace {
        $$ = katana_new_property_rule(parser, &$3);
    }
  ;

starting_style:
    KATANA_CSS_STARTING_STYLE_SYM maybe_space '{' at_rule_header_end at_rule_body_start maybe_space block_rule_body closing_brace {
        $$ = katana_new_starting_style_rule(parser, $7);
    }
  ;

page_pseudo:
    ':' KATANA_CSS_IDENT {
        $$ = katana_format_page_pseudo(parser, &$2);
    }
  ;

page_pseudo_list:
    page_pseudo { $$ = $1; }
  | page_pseudo_list page_pseudo {
        $$ = katana_concat_strings3(parser, &$1, "", &$2);
    }
  ;

page_selector:
    KATANA_CSS_IDENT maybe_space { $$ = $1; }
  | page_pseudo_list maybe_space { $$ = $1; }
  | KATANA_CSS_IDENT page_pseudo_list maybe_space {
        $$ = katana_concat_strings3(parser, &$1, "", &$2);
    }
  ;

page_selector_list:
    page_selector { $$ = $1; }
  | page_selector_list ',' maybe_space page_selector {
        $$ = katana_concat_strings3(parser, &$1, ", ", &$4);
    }
  ;

page_margin_rule:
    KATANA_CSS_ATKEYWORD maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace {
        $$ = katana_new_page_margin_rule(parser, &$1);
    }
  ;

page_rule_items:
    /* empty */
  | page_rule_items declaration ';' maybe_space
  | page_rule_items page_margin_rule maybe_space {
        katana_add_nested_rule(parser, $2);
    }
  ;

page_body:
    page_rule_items
  | page_rule_items declaration
  ;

page:
    KATANA_CSS_PAGE_SYM maybe_space page_selector_list '{' before_style_body at_rule_body_start maybe_space_before_declaration page_body closing_brace {
        $$ = katana_new_page_rule(parser, &$3);
    }
  | KATANA_CSS_PAGE_SYM maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration page_body closing_brace {
        KatanaParserString empty = {nullptr, 0, 0};
        $$ = katana_new_page_rule(parser, &empty);
    }
  ;

counter_style:
    KATANA_CSS_COUNTER_STYLE_SYM maybe_space KATANA_CSS_IDENT maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace {
        $$ = katana_new_counter_style_rule(parser, &$3);
    }
  ;

position_try:
    KATANA_CSS_POSITION_TRY_SYM maybe_space KATANA_CSS_CUSTOM_IDENT maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace {
        $$ = katana_new_position_try_rule(parser, &$3);
    }
  ;

view_transition:
    KATANA_CSS_VIEW_TRANSITION_SYM maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace {
        $$ = katana_new_view_transition_rule(parser);
    }
  ;

font_palette_values:
    KATANA_CSS_FONT_PALETTE_VALUES_SYM maybe_space KATANA_CSS_CUSTOM_IDENT maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace {
        $$ = katana_new_font_palette_values_rule(parser, &$3);
    }
  ;

font_feature_ident_family:
    KATANA_CSS_IDENT maybe_space { $$ = $1; }
  | font_feature_ident_family KATANA_CSS_IDENT maybe_space {
        $$ = katana_concat_strings3(parser, &$1, " ", &$2);
    }
  ;

font_feature_family:
    font_feature_ident_family { $$ = $1; }
  | KATANA_CSS_STRING maybe_space {
        $$ = katana_format_pseudo_arg(parser, &$1, true);
    }
  ;

font_feature_family_list:
    font_feature_family {
        $$ = katana_new_array(parser);
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$1), $$);
    }
  | font_feature_family_list ',' maybe_space font_feature_family {
        $$ = $1;
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$4), $$);
    }
  ;

font_feature_block:
    KATANA_CSS_ATKEYWORD maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration declaration_list closing_brace {
        $$ = katana_new_font_feature_block_rule(parser, &$1);
    }
  ;

font_feature_body:
    /* empty */ { $$ = nullptr; }
  | font_feature_body font_feature_block maybe_space {
        $$ = katana_rule_list_add(parser, $2, $1);
    }
  ;

font_feature_values:
    KATANA_CSS_FONT_FEATURE_VALUES_SYM maybe_space font_feature_family_list '{' at_rule_header_end at_rule_body_start maybe_space font_feature_body closing_brace {
        $$ = katana_new_font_feature_values_rule(parser, $3, $8);
    }
  ;

combinator:
    '+' maybe_space { $$ = KatanaSelectorRelationDirectAdjacent; }
  | '~' maybe_space { $$ = KatanaSelectorRelationIndirectAdjacent; }
  | '>' maybe_space { $$ = KatanaSelectorRelationChild; }
  | KATANA_CSS_COLUMN_COMBINATOR maybe_space { $$ = KatanaSelectorRelationColumn; }
  | '/' KATANA_CSS_IDENT '/' maybe_space {

        if ($2.length == 4 && katana_ascii_strncasecmp($2.data, "deep", 4) == 0)
            $$ = KatanaSelectorRelationShadowDeep;
        else
            YYERROR;
    
    }
  ;

maybe_unary_operator:
    unary_operator
  | /* empty */ { $$ = 1; }
  ;

unary_operator:
    '-' { $$ = -1; }
  | '+' { $$ = 1; }
  ;

maybe_space_before_declaration:
    maybe_space
  ;

before_selector_list:
    /* empty */
  ;

at_rule_header_end:
    /* empty */
  ;

at_selector_end:
    /* empty */
  ;

before_style_body:
    /* empty */ { katana_push_style_body(parser); }
  ;

ruleset:
    before_selector_list selector_list at_selector_end maybe_sgml_cd at_rule_header_end '{' before_style_body at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace { $$ = katana_new_style_rule(parser, $2); }
  | before_selector_list at_selector_end at_rule_header_end '{' before_style_body at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace { $$ = katana_new_style_rule(parser, katana_new_selector_list(parser)); }
  ;

nested_media:
    media_rule_start maybe_media_list '{' before_style_body at_rule_header_end at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace {
        $$ = katana_new_nested_media_rule(parser, $2);
    }
  ;

nested_supports:
    before_supports_rule KATANA_CSS_SUPPORTS_SYM maybe_space supports_condition at_supports_rule_header_end '{' before_style_body at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace {
        $$ = katana_new_nested_supports_rule(parser, &$4);
    }
  ;

nested_layer:
    KATANA_CSS_LAYER_SYM maybe_space layer_name maybe_space semi_or_eof {
        KatanaArray *names = katana_new_array(parser);
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$3), names);
        $$ = katana_new_layer_rule(parser, names, NULL);
    }
  | KATANA_CSS_LAYER_SYM maybe_space layer_name maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace {
        KatanaArray *names = katana_new_array(parser);
        katana_array_add(parser, (void *) katana_string_to_characters(parser, &$3), names);
        $$ = katana_new_nested_layer_rule(parser, names);
    }
  | KATANA_CSS_LAYER_SYM maybe_space '{' before_style_body at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace {
        $$ = katana_new_nested_layer_rule(parser, NULL);
    }
  ;

nested_container:
    KATANA_CSS_CONTAINER_SYM maybe_space container_name_opt container_condition container_query_rest '{' before_style_body at_rule_header_end at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace {
        if ($5.data != nullptr && $5.length > 0) {
            KatanaParserString first = ($3.data != nullptr && $3.length > 0)
                ? katana_concat_strings3(parser, &$3, " ", &$4)
                : $4;
            KatanaParserString combined = katana_concat_strings3(parser, &first, ", ", &$5);
            KatanaParserString empty = {nullptr, 0, 0};
            $$ = katana_new_nested_container_rule(parser, &empty, &combined);
        } else {
            $$ = katana_new_nested_container_rule(parser, &$3, &$4);
        }
    }
  ;

nested_scope:
    KATANA_CSS_SCOPE_SYM maybe_space scope_root_opt scope_limit_opt '{' before_style_body at_rule_header_end at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace {
        $$ = katana_new_nested_scope_rule(parser, $3, $4);
    }
  ;

nested_starting_style:
    KATANA_CSS_STARTING_STYLE_SYM maybe_space '{' before_style_body at_rule_header_end at_rule_body_start maybe_space_before_declaration style_rule_body closing_brace {
        $$ = katana_new_nested_starting_style_rule(parser);
    }
  ;

nested_at_rule:
    nested_media
  | nested_supports
  | nested_layer
  | nested_container
  | nested_scope
  | nested_starting_style
  ;

nested_simple_selector:
    specifier_list {
        $$ = katana_rewrite_specifier_with_namespace_if_needed(parser, $1);
        if (!$$)
            YYERROR;
    }
  | KATANA_CSS_NESTED_IDENT {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchTag;
        $$->tag = katana_new_qualified_name(parser, NULL, &$1, &parser->default_namespace);
    }
  | KATANA_CSS_NESTED_IDENT specifier_list {
        $$ = katana_rewrite_specifier_with_element_name(parser, &$1, $2);
        if (!$$)
            YYERROR;
    }
  | KATANA_CSS_NESTED_IDENT '|' element_name {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchTag;
        $$->tag = katana_new_qualified_name(parser, &$1, &$3, &$1);
    }
  | KATANA_CSS_NESTED_IDENT '|' element_name specifier_list {
        $$ = katana_rewrite_specifier_with_element_name(parser, &$3, $4);
        if (!$$)
            YYERROR;
        $$->tag = katana_new_qualified_name(parser, &$1, &$3, &$1);
    }
  | KATANA_CSS_NESTED_IDENT '|' specifier_list {
        KatanaParserString star = kKatanaAsteriskString;
        $$ = katana_rewrite_specifier_with_element_name(parser, &star, $3);
        if (!$$)
            YYERROR;
        $$->tag = katana_new_qualified_name(parser, &$1, &star, &$1);
    }
  | '*' {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchTag;
        KatanaParserString star = kKatanaAsteriskString;
        $$->tag = katana_new_qualified_name(parser, NULL, &star, &parser->default_namespace);
    }
  | '*' specifier_list {
        KatanaParserString star = kKatanaAsteriskString;
        $$ = katana_rewrite_specifier_with_element_name(parser, &star, $2);
        if (!$$)
            YYERROR;
    }
  ;

nested_selector:
    nested_simple_selector
  | combinator simple_selector {
        $$ = katana_prepend_combinator_to_selector(parser, $1, $2);
    }
  | nested_selector KATANA_CSS_WHITESPACE
  | nested_selector KATANA_CSS_WHITESPACE simple_selector {
        $$ = $3;
        KatanaSelector *end = $$;
        if (NULL != end) {
            while (NULL != end->tagHistory)
                end = end->tagHistory;
            end->relation = KatanaSelectorRelationDescendant;
            end->tagHistory = katana_sink_floating_selector(parser, $1);
        }
    }
  | nested_selector combinator simple_selector {
        $$ = $3;
        KatanaSelector *end = $$;
        if (NULL != end) {
            while (NULL != end->tagHistory)
                end = end->tagHistory;
            end->relation = $2;
            end->tagHistory = katana_sink_floating_selector(parser, $1);
        }
    }
  ;

nested_selector_list:
    nested_selector {
        $$ = katana_new_selector_list(parser);
        katana_selector_list_add(parser, katana_sink_floating_selector(parser, $1), $$);
    }
  | nested_selector_list ',' maybe_space selector {
        $$ = $1;
        katana_selector_list_add(parser, katana_sink_floating_selector(parser, $4), $$);
    }
  | nested_selector_list ',' maybe_space combinator selector {
        $$ = $1;
        katana_selector_list_add(parser, katana_sink_floating_selector(parser, katana_prepend_combinator_to_selector(parser, $4, $5)), $$);
    }
  ;

nested_ruleset:
    nested_selector_list '{' before_style_body maybe_space_before_declaration style_rule_body closing_brace {
        $$ = katana_new_style_rule(parser, $1);
    }
  ;

style_rule_body:
    style_rule_items
  | style_rule_items declaration
  ;

style_rule_items:
    /* empty */
  | style_rule_items declaration ';' maybe_space
  | style_rule_items nested_ruleset maybe_space {
        katana_add_nested_rule(parser, $2);
    }
  | style_rule_items nested_at_rule maybe_space {
        katana_add_nested_rule(parser, $2);
    }
  ;

before_selector_group_item:
    /* empty */
  ;

selector_list:
    selector {

        $$ = katana_new_selector_list(parser);
        katana_selector_list_add(parser, katana_sink_floating_selector(parser, $1), $$);
    
    }
  | selector_list at_selector_end ',' maybe_space before_selector_group_item selector {

        $$ = $1;
        katana_selector_list_add(parser, katana_sink_floating_selector(parser, $6), $$);
    
    }
  ;

selector:
    simple_selector
  | selector KATANA_CSS_WHITESPACE
  | selector KATANA_CSS_WHITESPACE simple_selector {

        $$ = $3;
        KatanaSelector * end = $$;
        if ( NULL != end ) {
            while (NULL != end->tagHistory)
                end = end->tagHistory;
            end->relation = KatanaSelectorRelationDescendant;
            // if ($1->isContentPseudoElement())
            //     end->setRelationIsAffectedByPseudoContent();
            end->tagHistory = katana_sink_floating_selector(parser, $1);
        }
    
    }
  | selector combinator simple_selector {

        $$ = $3;
        KatanaSelector * end = $$;
        if ( NULL != end ) {
            while (NULL != end->tagHistory)
                end = end->tagHistory;
            end->relation = $2;
            // if ($1->isContentPseudoElement())
            //     end->setRelationIsAffectedByPseudoContent();
            end->tagHistory = katana_sink_floating_selector(parser, $1);
        }
    
    }
  ;

namespace_selector:
    '|' { $$ = (KatanaParserString){nullptr, 0, 0}; }
  | '*' '|' { $$ = kKatanaAsteriskString; }
  | KATANA_CSS_IDENT '|'
  | KATANA_CSS_NESTED_IDENT '|'
  ;

simple_selector:
    element_name {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchTag;
        $$->tag = katana_new_qualified_name(parser, NULL, &$1, &parser->default_namespace);
    
    }
  | element_name specifier_list {

        $$ = katana_rewrite_specifier_with_element_name(parser, &$1, $2);
        if (!$$)
            YYERROR;
    
    }
  | specifier_list {

        $$ = katana_rewrite_specifier_with_namespace_if_needed(parser, $1);
        if (!$$)
            YYERROR;
    
    }
  | namespace_selector element_name {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchTag;
        $$->tag = katana_new_qualified_name(parser, &$1, &$2, &$1);
        // $$ = parser->createFloatingSelectorWithTagName(parser->determineNameInNamespace($1, $2));
        // if (!$$)
        //     YYERROR;
    
    }
  | namespace_selector element_name specifier_list {

        $$ = katana_rewrite_specifier_with_element_name(parser, &$2, $3);
        if (!$$)
            YYERROR;
        $$->tag = katana_new_qualified_name(parser, &$1, &$2, &$1);
    
    }
  | namespace_selector specifier_list {

        KatanaParserString star = kKatanaAsteriskString;
        $$ = katana_rewrite_specifier_with_element_name(parser, &star, $2);
        if (!$$)
            YYERROR;
        $$->tag = katana_new_qualified_name(parser, &$1, &star, &$1);
    
    }
  ;

element_name:
    KATANA_CSS_IDENT {

        // FIXME: 标签名是否区分大写
        // if (parser->m_context.isHTMLDocument())
        //     parser->tokenToLowerCase($1);
        $$ = $1;
    
    }
  | KATANA_CSS_NESTED_IDENT { $$ = $1; }
  | '*' { $$ = kKatanaAsteriskString; }
  ;

specifier_list:
    specifier
  | specifier_list specifier { $$ = katana_rewrite_specifiers(parser, $1, $2); }
  ;

specifier:
    KATANA_CSS_IDSEL {

        $$ = katana_new_selector(parser);
        $$->match =KatanaSelectorMatchId;
        // if (isQuirksModeBehavior(parser->m_context.mode()))
            // parser->tokenToLowerCase($1);
        katana_selector_set_value(parser, $$, &$1);
    
    }
  | KATANA_CSS_HEX {

        if ($1.data[0] >= '0' && $1.data[0] <= '9') {
            YYERROR;
        } else {
            $$ = katana_new_selector(parser);
            $$->match =KatanaSelectorMatchId;
            // if (isQuirksModeBehavior(parser->m_context.mode()))
                // parser->tokenToLowerCase($1);
            katana_selector_set_value(parser, $$, &$1);
        }
    
    }
  | class
  | attrib
  | pseudo
  | '&' {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchNesting;
    }
  ;

class:
    '.' KATANA_CSS_IDENT {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchClass;
        // if (isQuirksModeBehavior(parser->m_context.mode()))
        //     parser->tokenToLowerCase($2);
        katana_selector_set_value(parser, $$, &$2);
    
    }
  ;

attr_name:
    KATANA_CSS_IDENT maybe_space {

        // if (parser->m_context.isHTMLDocument())
        //     parser->tokenToLowerCase($1);
        $$ = $1;
    
    }
  ;

attr_match_type:
    KATANA_CSS_IDENT maybe_space {

        KatanaAttributeMatchType attrMatchType = KatanaAttributeMatchTypeCaseSensitive;
        if (!katana_parse_attribute_match_type(parser, &attrMatchType, &$1))
            YYERROR;
        $$ = attrMatchType;
    
    }
  ;

maybe_attr_match_type:
    attr_match_type
  | /* empty */ { $$ = KatanaAttributeMatchTypeCaseSensitive; }
  ;

attrib:
    '[' maybe_space attr_name closing_square_bracket {

        $$ = katana_new_selector(parser);
        $$->data->attribute = katana_new_qualified_name(parser, NULL, &$3, NULL);
        $$->data->bits.attributeMatchType = KatanaAttributeMatchTypeCaseSensitive;
        $$->match = KatanaSelectorMatchAttributeSet;
    
    }
  | '[' maybe_space attr_name match maybe_space ident_or_string maybe_space maybe_attr_match_type closing_square_bracket {

        $$ = katana_new_selector(parser);
        $$->data->attribute = katana_new_qualified_name(parser, NULL, &$3, NULL);
        $$->data->bits.attributeMatchType = $8;
        $$->match = $4;
        katana_selector_set_value(parser, $$, &$6);
    
    }
  | '[' maybe_space namespace_selector attr_name closing_square_bracket {

        $$ = katana_new_selector(parser);
        $$->data->attribute = katana_new_qualified_name(parser, &$3, &$4, &$3);
        $$->data->bits.attributeMatchType = KatanaAttributeMatchTypeCaseSensitive;
        $$->match = KatanaSelectorMatchAttributeSet;
    
    }
  | '[' maybe_space namespace_selector attr_name match maybe_space ident_or_string maybe_space maybe_attr_match_type closing_square_bracket {

        $$ = katana_new_selector(parser);
        $$->data->attribute = katana_new_qualified_name(parser, &$3, &$4, &$3);
        $$->data->bits.attributeMatchType = $9;
        $$->match = $5;
        katana_selector_set_value(parser, $$, &$7);
    
    }
  | '[' selector_recovery closing_square_bracket { YYERROR; }
  ;

match:
    '=' { $$ = KatanaSelectorMatchAttributeExact; }
  | KATANA_CSS_INCLUDES { $$ = KatanaSelectorMatchAttributeList; }
  | KATANA_CSS_DASHMATCH { $$ = KatanaSelectorMatchAttributeHyphen; }
  | KATANA_CSS_BEGINSWITH { $$ = KatanaSelectorMatchAttributeBegin; }
  | KATANA_CSS_ENDSWITH { $$ = KatanaSelectorMatchAttributeEnd; }
  | KATANA_CSS_CONTAINS { $$ = KatanaSelectorMatchAttributeContain; }
  ;

ident_or_string:
    KATANA_CSS_IDENT
  | KATANA_CSS_STRING
  ;

pseudo:
    ':' error_location KATANA_CSS_IDENT {

        if (katana_string_is_function(&$3))
            YYERROR;
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_string_to_lowercase(parser, &$3);
        katana_selector_set_value(parser, $$, &$3);
        katana_selector_extract_pseudo_type($$);
        // if ($$->pseudo == KatanaSelectorPseudoUnknown) {
        //     katana_parser_report_error(parser, $2, InvalidSelectorPseudoCSSError);
        //     YYERROR;
    
    }
  | ':' ':' error_location KATANA_CSS_IDENT {

        if (katana_string_is_function(&$4))
            YYERROR;
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoElement;
        katana_string_to_lowercase(parser, &$4);
        katana_selector_set_value(parser, $$, &$4);
        katana_selector_extract_pseudo_type($$);
        // FIXME: This call is needed to force selector to compute the pseudoType early enough.
        // CSSSelector::PseudoType type = $$->pseudoType();
        // if (type == CSSSelector::PseudoUnknown) {
        //     katana_parser_report_error(parser, $3, InvalidSelectorPseudoCSSError);
        //     YYERROR;
    
    }
  | ':' KATANA_CSS_ANYFUNCTION maybe_space selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        $$->pseudo = KatanaPseudoAny;
        katana_adopt_selector_list(parser, $4, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
    }
  | ':' KATANA_CSS_ANYFUNCTION selector_recovery closing_parenthesis { YYERROR; }
  | ':' ':' KATANA_CSS_CUEFUNCTION maybe_space selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoElement;
        $$->pseudo = KatanaPseudoCue;
        katana_adopt_selector_list(parser, $5, $$);
        katana_string_to_lowercase(parser, &$3);
        katana_selector_set_value(parser, $$, &$3);
    }
  | ':' ':' KATANA_CSS_CUEFUNCTION selector_recovery closing_parenthesis { YYERROR; }
  | ':' ':' KATANA_CSS_FUNCTION maybe_space selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoElement;
        katana_adopt_selector_list(parser, $5, $$);
        katana_string_to_lowercase(parser, &$3);
        katana_selector_set_value(parser, $$, &$3);
        katana_selector_extract_pseudo_type($$);
    }
  | ':' ':' KATANA_CSS_FUNCTION maybe_space maybe_unary_operator KATANA_CSS_INTEGER maybe_space closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoElement;
        katana_selector_set_argument_with_number(parser, $$, $5, &$6);
        katana_string_to_lowercase(parser, &$3);
        katana_selector_set_value(parser, $$, &$3);
        katana_selector_extract_pseudo_type($$);
    }
  | ':' ':' KATANA_CSS_FUNCTION selector_recovery closing_parenthesis { YYERROR; }
  | ':' KATANA_CSS_FUNCTION maybe_space KATANA_CSS_NTH maybe_space closing_parenthesis {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_selector_set_argument(parser, $$, &$4);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);
        // CSSSelector::PseudoType type = $$->pseudoType();
        // if (type == CSSSelector::PseudoUnknown)
        //     YYERROR;
    
    }
  | ':' KATANA_CSS_FUNCTION maybe_space KATANA_CSS_NTH maybe_space KATANA_CSS_OF maybe_space selector_list closing_parenthesis {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_selector_set_argument(parser, $$, &$4);
        katana_adopt_selector_list(parser, $8, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);

    }
  | ':' KATANA_CSS_FUNCTION maybe_space maybe_unary_operator KATANA_CSS_INTEGER maybe_space closing_parenthesis {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_selector_set_argument_with_number(parser, $$, $4, &$5);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);
    //     $$ = parser->createFloatingSelector();
    //     $$->setMatch(CSSSelector::PseudoClass);
    //     $$->setArgument(AtomicString::number($4 * $5));
    //     $$->setValue($2);
    //     CSSSelector::PseudoType type = $$->pseudoType();
    //     if (type == CSSSelector::PseudoUnknown)
            // YYERROR;
    
    }
  | ':' KATANA_CSS_FUNCTION maybe_space maybe_unary_operator KATANA_CSS_INTEGER maybe_space KATANA_CSS_OF maybe_space selector_list closing_parenthesis {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_selector_set_argument_with_number(parser, $$, $4, &$5);
        katana_adopt_selector_list(parser, $9, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);

    }
  | ':' KATANA_CSS_FUNCTION maybe_space KATANA_CSS_IDENT maybe_space closing_parenthesis {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_selector_set_argument(parser, $$, &$4);
        
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);
    
    }
  | ':' KATANA_CSS_FUNCTION maybe_space KATANA_CSS_CUSTOM_IDENT maybe_space closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_selector_set_argument(parser, $$, &$4);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);
    }
  | ':' KATANA_CSS_FUNCTION maybe_space KATANA_CSS_STRING maybe_space closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        KatanaParserString quoted = katana_format_pseudo_arg(parser, &$4, true);
        katana_selector_set_argument(parser, $$, &quoted);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);
    }
  | ':' KATANA_CSS_FUNCTION maybe_space lang_arg ',' maybe_space lang_arg_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        KatanaParserString args = katana_concat_strings3(parser, &$4, ", ", &$7);
        katana_selector_set_argument(parser, $$, &args);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);
    }
  | ':' KATANA_CSS_FUNCTION maybe_space KATANA_CSS_IDENT maybe_space KATANA_CSS_OF maybe_space selector_list closing_parenthesis {

        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        katana_selector_set_argument(parser, $$, &$4);
        katana_adopt_selector_list(parser, $8, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
        katana_selector_extract_pseudo_type($$);

    }
  | ':' KATANA_CSS_FUNCTION selector_recovery closing_parenthesis { YYERROR; }
  | ':' KATANA_CSS_NOTFUNCTION maybe_space selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        $$->pseudo = KatanaPseudoNot;
        katana_adopt_selector_list(parser, $4, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
    }
  | ':' KATANA_CSS_NOTFUNCTION selector_recovery closing_parenthesis { YYERROR; }
  | ':' KATANA_CSS_HASFUNCTION maybe_space relative_selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        $$->pseudo = KatanaPseudoHas;
        katana_adopt_selector_list(parser, $4, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
    }
  | ':' KATANA_CSS_HASFUNCTION selector_recovery closing_parenthesis { YYERROR; }
  | ':' KATANA_CSS_ISFUNCTION maybe_space forgiving_selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        $$->pseudo = KatanaPseudoIs;
        katana_adopt_selector_list(parser, $4, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
    }
  | ':' KATANA_CSS_WHEREFUNCTION maybe_space forgiving_selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        $$->pseudo = KatanaPseudoWhere;
        katana_adopt_selector_list(parser, $4, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
    }
  | ':' KATANA_CSS_HOSTFUNCTION maybe_space selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        $$->pseudo = KatanaPseudoHost;
        katana_adopt_selector_list(parser, $4, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
    }
  | ':' KATANA_CSS_HOSTFUNCTION selector_recovery closing_parenthesis { YYERROR; }
  | ':' KATANA_CSS_HOSTCONTEXTFUNCTION maybe_space selector_list closing_parenthesis {
        $$ = katana_new_selector(parser);
        $$->match = KatanaSelectorMatchPseudoClass;
        $$->pseudo = KatanaPseudoHostContext;
        katana_adopt_selector_list(parser, $4, $$);
        katana_string_to_lowercase(parser, &$2);
        katana_selector_set_value(parser, $$, &$2);
    }
  | ':' KATANA_CSS_HOSTCONTEXTFUNCTION selector_recovery closing_parenthesis { YYERROR; }
  ;

lang_arg:
    KATANA_CSS_IDENT maybe_space {
        $$ = katana_format_pseudo_arg(parser, &$1, false);
    }
  | KATANA_CSS_STRING maybe_space {
        $$ = katana_format_pseudo_arg(parser, &$1, true);
    }
  ;

lang_arg_list:
    lang_arg { $$ = $1; }
  | lang_arg_list ',' maybe_space lang_arg {
        $$ = katana_concat_strings3(parser, &$1, ", ", &$4);
    }
  ;

forgiving_selector_item:
    selector { $$ = $1; }
  | selector_recovery { yyerrok; $$ = nullptr; }
  ;

forgiving_selector_list:
    /* empty */ { $$ = katana_new_selector_list(parser); }
  | forgiving_selector_item {
        $$ = katana_new_selector_list(parser);
        if ($1)
            katana_selector_list_add(parser, katana_sink_floating_selector(parser, $1), $$);
    }
  | forgiving_selector_list at_selector_end ',' maybe_space before_selector_group_item forgiving_selector_item {
        $$ = $1;
        if ($6)
            katana_selector_list_add(parser, katana_sink_floating_selector(parser, $6), $$);
    }
  ;

forgiving_relative_selector_item:
    relative_selector { $$ = $1; }
  | selector_recovery { yyerrok; $$ = nullptr; }
  ;

forgiving_relative_selector_list:
    /* empty */ { $$ = katana_new_selector_list(parser); }
  | forgiving_relative_selector_item {
        $$ = katana_new_selector_list(parser);
        if ($1)
            katana_selector_list_add(parser, katana_sink_floating_selector(parser, $1), $$);
    }
  | forgiving_relative_selector_list ',' maybe_space forgiving_relative_selector_item {
        $$ = $1;
        if ($4)
            katana_selector_list_add(parser, katana_sink_floating_selector(parser, $4), $$);
    }
  ;

relative_selector:
    selector
  | combinator selector {
        $$ = katana_prepend_combinator_to_selector(parser, $1, $2);
    }
  ;

relative_selector_list:
    relative_selector {
        $$ = katana_new_selector_list(parser);
        katana_selector_list_add(parser, katana_sink_floating_selector(parser, $1), $$);
    }
  | relative_selector_list ',' maybe_space relative_selector {
        $$ = $1;
        katana_selector_list_add(parser, katana_sink_floating_selector(parser, $4), $$);
    }
  ;

selector_recovery:
    error error_location error_recovery
  ;

declaration_list:
    /* empty */ { $$ = false; }
  | declaration
  | decl_list declaration { $$ = $1 || $2; }
  | decl_list
  ;

decl_list:
    declaration ';' maybe_space {

        $$ = $1;
    
    }
  | decl_list declaration ';' maybe_space {

        $$ = $1 || $2;
    
    }
  ;

declaration:
    std_property ':' maybe_space error_location expr prio {

        $$ = katana_new_declaration(parser, &$1, $6, $5);
        if (!$$) {
            katana_parser_report_error(parser, $4, "InvalidPropertyValueCSSError");
        }
    
    }
  | std_property ':' maybe_space error_location prio {

        KatanaArray* empty_values = katana_new_value_list(parser);
        $$ = katana_new_declaration(parser, &$1, $5, empty_values);
        if (!$$) {
            katana_parser_report_error(parser, $4, "InvalidPropertyValueCSSError");
        }

    }
  | std_property ':' maybe_space error_location expr prio error error_recovery {

        /* When we encounter something like p {color: red !important fail;} we should drop the declaration */
        katana_parser_report_error(parser, $4, "InvalidPropertyValueCSSError");
        $$ = false;
    
    }
  | std_property ':' maybe_space error_location error error_recovery {

        katana_parser_report_error(parser, $4, "InvalidPropertyValueCSSError");
        $$ = false;
    
    }
  | std_property error error_location error_recovery {

        katana_parser_report_error(parser, $3, "PropertyDeclarationCSSError");
        $$ = false;
    
    }
  | error_location KATANA_CSS_CUSTOM_IDENT maybe_space ':' maybe_space custom_expr prio {
        $$ = katana_new_declaration(parser, &$2, $7, $6);
        if (!$$) {
            katana_parser_report_error(parser, $1, "InvalidPropertyValueCSSError");
        }
    }
  | error_location KATANA_CSS_CUSTOM_IDENT maybe_space ':' maybe_space prio {
        KatanaArray* empty_values = katana_new_value_list(parser);
        $$ = katana_new_declaration(parser, &$2, $6, empty_values);
        if (!$$) {
            katana_parser_report_error(parser, $1, "InvalidPropertyValueCSSError");
        }
    }
  | error_location KATANA_CSS_CUSTOM_IDENT maybe_space ':' maybe_space custom_expr prio error error_recovery {
        katana_parser_report_error(parser, $1, "InvalidPropertyValueCSSError");
        $$ = false;
    }
  | error_location KATANA_CSS_CUSTOM_IDENT maybe_space ':' maybe_space error error_recovery {
        katana_parser_report_error(parser, $1, "InvalidPropertyValueCSSError");
        $$ = false;
    }
  | error_location KATANA_CSS_CUSTOM_IDENT error error_recovery {
        katana_parser_report_error(parser, $1, "PropertyDeclarationCSSError");
        $$ = false;
    }
  | error error_location error_recovery {

        katana_parser_report_error(parser, $2, "PropertyDeclarationCSSError");
        $$ = false;
    
    }
  ;

std_property:
    error_location KATANA_CSS_IDENT maybe_space {

        $$ = $2;
    
    }
  ;

property:
    std_property
  | error_location KATANA_CSS_CUSTOM_IDENT maybe_space {
        $$ = $2;
    }
  ;

prio:
    KATANA_CSS_IMPORTANT_SYM maybe_space { $$ = true; }
  | /* empty */ { $$ = false; }
  ;

ident_list:
    KATANA_CSS_IDENT maybe_space {

        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, katana_new_ident_value(parser, &$1), $$);
    
    }
  | ident_list KATANA_CSS_IDENT maybe_space {

        $$ = $1;
        katana_value_list_add(parser, katana_new_ident_value(parser, &$2), $$);
    
    }
  ;

track_names_list:
    '(' maybe_space closing_parenthesis { $$ = katana_new_list_value(parser, NULL); }
  | '(' maybe_space ident_list closing_parenthesis { $$ = katana_new_list_value(parser, $3); }
  | '(' maybe_space expr_recovery closing_parenthesis { YYERROR; }
  ;

bracket_line_names:
    any_ident maybe_space {
        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, katana_new_ident_value(parser, &$1), $$);
    }
  | bracket_line_names any_ident maybe_space {
        $$ = $1;
        katana_value_list_add(parser, katana_new_ident_value(parser, &$2), $$);
    }
  ;

bracket_line_name_list:
    '[' maybe_space closing_square_bracket { $$ = katana_new_bracket_list_value(parser, NULL); }
  | '[' maybe_space bracket_line_names closing_square_bracket { $$ = katana_new_bracket_list_value(parser, $3); }
  | '[' maybe_space expr_recovery closing_square_bracket { YYERROR; }
  ;

custom_paren_expr:
    '(' maybe_space custom_expr_opt ')' maybe_space { $$ = $3; }
  ;

custom_bracket_expr:
    '[' maybe_space custom_expr_opt ']' maybe_space { $$ = $3; }
  ;

custom_brace_term:
    custom_term
  | ';' maybe_space { $$ = katana_new_operator_value(parser, ';'); }
  ;

custom_brace_items:
    /* empty */ { $$ = katana_new_value_list(parser); }
  | custom_brace_items custom_brace_term {
        $$ = $1;
        katana_value_list_add(parser, $2, $$);
    }
  ;

custom_brace_expr:
    '{' maybe_space custom_brace_items '}' maybe_space { $$ = $3; }
  ;

custom_term:
    custom_atom
  | function_token maybe_space custom_expr_opt closing_parenthesis maybe_space {
        $$ = katana_new_function_value(parser, &$1, $3);
    }
  | '+' maybe_space { $$ = katana_new_operator_value(parser, '+'); }
  | '-' maybe_space { $$ = katana_new_operator_value(parser, '-'); }
  | '*' maybe_space { $$ = katana_new_operator_value(parser, '*'); }
  | '/' maybe_space { $$ = katana_new_operator_value(parser, '/'); }
  | ',' maybe_space { $$ = katana_new_operator_value(parser, ','); }
  | '=' maybe_space { $$ = katana_new_operator_value(parser, '='); }
  | ':' maybe_space { $$ = katana_new_operator_value(parser, ':'); }
  | '<' maybe_space { $$ = katana_new_operator_value(parser, '<'); }
  | '>' maybe_space { $$ = katana_new_operator_value(parser, '>'); }
  | '~' maybe_space { $$ = katana_new_operator_value(parser, '~'); }
  | '.' maybe_space { $$ = katana_new_operator_value(parser, '.'); }
  | '&' maybe_space { $$ = katana_new_operator_value(parser, '&'); }
  | custom_paren_expr { $$ = katana_new_list_value(parser, $1); }
  | custom_bracket_expr { $$ = katana_new_bracket_list_value(parser, $1); }
  | custom_brace_expr { $$ = katana_new_brace_block_value(parser, $1); }
  ;

custom_expr:
    custom_term {
        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, $1, $$);
    }
  | custom_expr custom_term {
        $$ = $1;
        katana_value_list_add(parser, $2, $$);
    }
  ;

custom_expr_opt:
    /* empty */ { $$ = katana_new_value_list(parser); }
  | custom_expr
  ;

expr:
    term {

        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, $1, $$);
    
    }
  | expr operator term {

        $$ = $1;
        katana_value_list_add(parser, katana_new_operator_value(parser, $2), $$);
        katana_value_list_add(parser, $3, $$);
    
    }
  | expr term {

        $$ = $1;
        katana_value_list_add(parser, $2, $$);
    
    }
  ;

expr_recovery:
    error error_location error_recovery { katana_parser_report_error(parser, $2, "PropertyDeclarationCSSError"); }
  ;

operator:
    '/' maybe_space { $$ = '/'; }
  | ',' maybe_space { $$ = ','; }
  | '=' maybe_space { $$ = '='; }
  ;

custom_atom:
    unary_term maybe_space
  | KATANA_CSS_STRING maybe_space { $$ = katana_new_value(parser); $$->id = KatanaValueInvalid; $$->isInt = false; katana_value_set_string(parser, $$, &$1); $$->unit = KATANA_VALUE_STRING; }
  | KATANA_CSS_IDENT maybe_space { $$ = katana_new_ident_value(parser, &$1); }
  | KATANA_CSS_NESTED_IDENT maybe_space { $$ = katana_new_ident_value(parser, &$1); }
  | KATANA_CSS_CUSTOM_IDENT maybe_space { $$ = katana_new_ident_value(parser, &$1); }
  | KATANA_CSS_DIMEN maybe_space { $$ = katana_new_value(parser); $$->id = KatanaValueInvalid; katana_value_set_string(parser, $$, &$1); $$->isInt = false; $$->unit = KATANA_VALUE_DIMENSION; }
  | KATANA_CSS_URI maybe_space { $$ = katana_new_value(parser); $$->id = KatanaValueInvalid; katana_value_set_string(parser, $$, &$1); $$->isInt = false; $$->unit = KATANA_VALUE_URI; }
  | KATANA_CSS_UNICODERANGE maybe_space { $$ = katana_new_value(parser); $$->id = KatanaValueInvalid; katana_value_set_string(parser, $$, &$1); $$->isInt = false; $$->unit = KATANA_VALUE_UNICODE_RANGE; }
  | KATANA_CSS_HEX maybe_space { $$ = katana_new_value(parser); $$->id = KatanaValueInvalid; katana_value_set_string(parser, $$, &$1); $$->isInt = false; $$->unit = KATANA_VALUE_PARSER_HEXCOLOR; }
  | '#' maybe_space {
        $$ = katana_new_value(parser);
        $$->id = KatanaValueInvalid;
        KatanaParserString tmp = {"", 0, 0};
        katana_value_set_string(parser, $$, &tmp);
        $$->isInt = false;
        $$->unit = KATANA_VALUE_PARSER_HEXCOLOR;
    }
  | var_function maybe_space
  | if_function maybe_space
  | calc_function maybe_space
  | '%' maybe_space { /* Handle width: %; */ $$ = katana_new_value(parser); $$->id = KatanaValueInvalid; $$->isInt = false; $$->unit = 0; }
  | '!' maybe_space { $$ = katana_new_operator_value(parser, '!'); }
  ;

unsigned_term:
    custom_atom
  | function maybe_space
  ;

term:
    unsigned_term
  | unary_operator unary_term maybe_space {

      $$ = $2;
      // $$->fValue *= $1;
      katana_value_set_sign(parser, $$, $1);

  
    }
  | unary_operator KATANA_CSS_DIMEN maybe_space {
        $$ = katana_new_value(parser);
        $$->id = KatanaValueInvalid;
        if ($1 < 0) {
            $$->string = katana_string_to_characters_with_prefix_char(parser, &$2, '-');
        } else {
            katana_value_set_string(parser, $$, &$2);
        }
        $$->isInt = false;
        $$->unit = KATANA_VALUE_DIMENSION;
    }
  | track_names_list maybe_space
  | bracket_line_name_list maybe_space
  ;

unary_term:
    KATANA_CSS_INTEGER { $$ = katana_new_number_value(parser, 1, &$1, KATANA_VALUE_NUMBER); $$->isInt = true; }
  | KATANA_CSS_FLOATTOKEN { $$ = katana_new_number_value(parser, 1, &$1, KATANA_VALUE_NUMBER); }
  | KATANA_CSS_PERCENTAGE { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_PERCENTAGE); }
  | KATANA_CSS_PXS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_PX); }
  | KATANA_CSS_CMS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CM); }
  | KATANA_CSS_MMS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_MM); }
  | KATANA_CSS_INS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_IN); }
  | KATANA_CSS_PTS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_PT); }
  | KATANA_CSS_PCS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_PC); }
  | KATANA_CSS_DEGS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DEG); }
  | KATANA_CSS_RADS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_RAD); }
  | KATANA_CSS_GRADS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_GRAD); }
  | KATANA_CSS_TURNS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_TURN); }
  | KATANA_CSS_MSECS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_MS); }
  | KATANA_CSS_SECS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_S); }
  | KATANA_CSS_HERTZ { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_HZ); }
  | KATANA_CSS_KHERTZ { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_KHZ); }
  | KATANA_CSS_EMS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_EMS); }
  | KATANA_CSS_EXS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_EXS); }
  | KATANA_CSS_REMS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_REMS); /* if (parser->m_styleSheet) parser->m_styleSheet->parserSetUsesRemUnits(true); */ }
  | KATANA_CSS_CHS { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CHS); }
  | KATANA_CSS_VW { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_VW); }
  | KATANA_CSS_VH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_VH); }
  | KATANA_CSS_VMIN { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_VMIN); }
  | KATANA_CSS_VMAX { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_VMAX); }
  | KATANA_CSS_DPPX { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DPPX); }
  | KATANA_CSS_DPI { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DPI); }
  | KATANA_CSS_DPCM { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DPCM); }
  | KATANA_CSS_FR { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_FR); }
  | KATANA_CSS_SVMIN { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_SVMIN); }
  | KATANA_CSS_SVMAX { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_SVMAX); }
  | KATANA_CSS_LVMIN { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_LVMIN); }
  | KATANA_CSS_LVMAX { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_LVMAX); }
  | KATANA_CSS_DVMIN { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DVMIN); }
  | KATANA_CSS_DVMAX { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DVMAX); }
  | KATANA_CSS_CQMIN { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CQMIN); }
  | KATANA_CSS_CQMAX { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CQMAX); }
  | KATANA_CSS_RCAP { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_RCAP); }
  | KATANA_CSS_SVW { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_SVW); }
  | KATANA_CSS_SVH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_SVH); }
  | KATANA_CSS_SVI { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_SVI); }
  | KATANA_CSS_SVB { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_SVB); }
  | KATANA_CSS_LVW { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_LVW); }
  | KATANA_CSS_LVH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_LVH); }
  | KATANA_CSS_LVI { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_LVI); }
  | KATANA_CSS_LVB { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_LVB); }
  | KATANA_CSS_DVW { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DVW); }
  | KATANA_CSS_DVH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DVH); }
  | KATANA_CSS_DVI { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DVI); }
  | KATANA_CSS_DVB { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DVB); }
  | KATANA_CSS_CQW { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CQW); }
  | KATANA_CSS_CQH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CQH); }
  | KATANA_CSS_CQI { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CQI); }
  | KATANA_CSS_CQB { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CQB); }
  | KATANA_CSS_RLH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_RLH); }
  | KATANA_CSS_CAP { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_CAP); }
  | KATANA_CSS_REX { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_REX); }
  | KATANA_CSS_RCH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_RCH); }
  | KATANA_CSS_RIC { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_RIC); }
  | KATANA_CSS_VI { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_VI); }
  | KATANA_CSS_VB { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_VB); }
  | KATANA_CSS_LH { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_LH); }
  | KATANA_CSS_IC { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_IC); }
  | KATANA_CSS_Q { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_Q); }
  | KATANA_CSS_X { $$ = katana_new_dimension_value(parser, &$1, KATANA_VALUE_DPPX); }
  ;

function_token:
    KATANA_CSS_FUNCTION
  | KATANA_CSS_ANYFUNCTION
  | KATANA_CSS_ISFUNCTION
  | KATANA_CSS_WHEREFUNCTION
  | KATANA_CSS_CUEFUNCTION
  | KATANA_CSS_NOTFUNCTION
  | KATANA_CSS_HASFUNCTION
  | KATANA_CSS_SUPPORTS_SELECTOR
  | KATANA_CSS_HOSTFUNCTION
  | KATANA_CSS_HOSTCONTEXTFUNCTION
  ;

function:
    function_token maybe_space expr closing_parenthesis { $$ = katana_new_function_value(parser, &$1, $3); }
  | function_token maybe_space expr ',' maybe_space closing_parenthesis {
        katana_value_list_add(parser, katana_new_operator_value(parser, ','), $3);
        $$ = katana_new_function_value(parser, &$1, $3);
    }
  | function_token maybe_space closing_parenthesis { $$ = katana_new_function_value(parser, &$1, NULL); }
  | function_token maybe_space expr_recovery closing_parenthesis { YYERROR; }
  ;

var_function:
    KATANA_CSS_VARFUNCTION maybe_space KATANA_CSS_CUSTOM_IDENT maybe_space closing_parenthesis {
        KatanaArray *args = katana_new_value_list(parser);
        katana_value_list_add(parser, katana_new_ident_value(parser, &$3), args);
        $$ = katana_new_function_value(parser, &$1, args);
    }
  | KATANA_CSS_VARFUNCTION maybe_space KATANA_CSS_CUSTOM_IDENT maybe_space ',' maybe_space custom_expr_opt closing_parenthesis {
        KatanaArray *args = katana_new_value_list(parser);
        katana_value_list_add(parser, katana_new_ident_value(parser, &$3), args);
        katana_value_list_add(parser, katana_new_operator_value(parser, ','), args);
        if ($7 != nullptr && $7->length > 0)
            katana_value_list_steal_values(parser, $7, args);
        $$ = katana_new_function_value(parser, &$1, args);
    }
  | KATANA_CSS_VARFUNCTION maybe_space expr_recovery closing_parenthesis { YYERROR; }
  ;

if_function:
    KATANA_CSS_IFFUNCTION maybe_space custom_brace_items closing_parenthesis {
        $$ = katana_new_function_value(parser, &$1, $3);
    }
  | KATANA_CSS_IFFUNCTION maybe_space expr_recovery closing_parenthesis { YYERROR; }
  ;

calc_func_term:
    unary_term
  | unary_operator unary_term { $$ = $2; katana_value_set_sign(parser, $$, $1); }
  | KATANA_CSS_IDENT { $$ = katana_new_ident_value(parser, &$1); }
  | unary_operator KATANA_CSS_IDENT {
        $$ = katana_new_value(parser);
        $$->id = KatanaValueInvalid;
        if ($1 < 0) {
            $$->string = katana_string_to_characters_with_prefix_char(parser, &$2, '-');
        } else {
            katana_value_set_string(parser, $$, &$2);
        }
        $$->isInt = false;
        $$->unit = KATANA_VALUE_IDENT;
    }
  | function
  | var_function
  | if_function
  | calc_function
  ;

calc_func_operator:
    space '+' space { $$ = '+'; }
  | space '-' space { $$ = '-'; }
  | maybe_space '*' maybe_space { $$ = '*'; }
  | maybe_space '/' maybe_space { $$ = '/'; }
  ;

calc_func_paren_expr:
    '(' maybe_space calc_func_expr maybe_space closing_parenthesis {

        $$ = $3;
        katana_value_list_insert(parser, katana_new_operator_value(parser, '('), 0, $$);
        katana_value_list_add(parser, katana_new_operator_value(parser, ')'), $$);
    
    }
  | unary_operator '(' maybe_space calc_func_expr maybe_space closing_parenthesis {

        $$ = $4;
        katana_value_list_insert(parser, katana_new_operator_value(parser, '('), 0, $$);
        if ($1 < 0) {
            katana_value_list_insert(parser, katana_new_operator_value(parser, '-'), 0, $$);
        }
        katana_value_list_add(parser, katana_new_operator_value(parser, ')'), $$);

    }
  | '(' maybe_space expr_recovery closing_parenthesis { YYERROR; }
  | unary_operator '(' maybe_space expr_recovery closing_parenthesis { YYERROR; }
  ;

calc_func_expr:
    calc_func_term {

        $$ = katana_new_value_list(parser);
        katana_value_list_add(parser, $1, $$);
    
    }
  | calc_func_expr calc_func_operator calc_func_term {

        $$ = $1;
        katana_value_list_add(parser, katana_new_operator_value(parser, $2), $$);
        katana_value_list_add(parser, $3, $$);
    
    }
  | calc_func_expr calc_func_operator calc_func_paren_expr {

        $$ = $1;
        katana_value_list_add(parser, katana_new_operator_value(parser, $2), $$);
        katana_value_list_steal_values(parser, $3, $$);
    
    }
  | calc_func_paren_expr
  ;

calc_func_arg_list:
    calc_func_expr maybe_space { $$ = $1; }
  | calc_func_arg_list ',' maybe_space calc_func_expr maybe_space {
        $$ = $1;
        katana_value_list_add(parser, katana_new_operator_value(parser, ','), $$);
        katana_value_list_steal_values(parser, $4, $$);
    }
  ;

calc_function:
    KATANA_CSS_CALCFUNCTION maybe_space calc_func_expr maybe_space closing_parenthesis { $$ = katana_new_function_value(parser, &$1, $3); }
  | KATANA_CSS_CALCFUNCTION maybe_space expr_recovery closing_parenthesis { YYERROR; }
  | KATANA_CSS_MATHFUNCTION maybe_space calc_func_arg_list closing_parenthesis { $$ = katana_new_function_value(parser, &$1, $3); }
  | KATANA_CSS_MATHFUNCTION maybe_space expr_recovery closing_parenthesis { YYERROR; }
  ;

unknown_at_rule:
    KATANA_CSS_ATKEYWORD rule_error_recovery semi_or_eof {
        $$ = katana_new_unknown_rule(parser, &$1);
    }
  | KATANA_CSS_ATKEYWORD rule_error_recovery invalid_block {
        $$ = katana_new_unknown_rule(parser, &$1);
    }
  ;

at_rule_recovery:
    at_rule_header_recovery at_invalid_rule_header_end at_rule_end
  ;

at_rule_header_recovery:
    error error_location rule_error_recovery { katana_parser_report_error(parser, $2, "InvalidRuleCSSError"); }
  ;

at_rule_end:
    at_invalid_rule_header_end semi_or_eof
  | at_invalid_rule_header_end invalid_block
  ;

regular_invalid_at_rule_header:
    keyframes_rule_start at_rule_header_recovery
  | before_font_face_rule KATANA_CSS_FONT_FACE_SYM at_rule_header_recovery
  | before_supports_rule KATANA_CSS_SUPPORTS_SYM error error_location rule_error_recovery {

        // katana_parser_report_error(parser, $4, InvalidSupportsConditionCSSError);
        // parser->popSupportsRuleData();
    
    }
  | import_rule_start at_rule_header_recovery
  ;

invalid_rule:
    error error_location rule_error_recovery at_invalid_rule_header_end invalid_block { katana_parser_report_error(parser, $2, "InvalidRuleCSSError invalid_rule"); }
  | regular_invalid_at_rule_header at_invalid_rule_header_end ';'
  | regular_invalid_at_rule_header at_invalid_rule_header_end invalid_block
  | media_rule_start maybe_media_list ';'
  ;

invalid_rule_header:
    error error_location rule_error_recovery at_invalid_rule_header_end { katana_parser_report_error(parser, $2, "InvalidRuleCSSError invalid_rule_header"); }
  | regular_invalid_at_rule_header at_invalid_rule_header_end
  | media_rule_start maybe_media_list
  ;

at_invalid_rule_header_end:
    /* empty */
  ;

invalid_block:
    '{' error_recovery closing_brace { katana_parser_report_error(parser, parser->position, "invalidBlockHit"); }
  ;

invalid_square_brackets_block:
    '[' error_recovery closing_square_bracket
  ;

invalid_parentheses_block:
    opening_parenthesis error_recovery closing_parenthesis
  ;

opening_parenthesis:
    '('
  | function_token
  ;

error_location:
    /* empty */ { $$ = katana_parser_current_location(parser, &yylloc); }
  ;

location_label:
    /* empty */ {

        // parser->setLocationLabel(parser->currentLocation());
    
    }
  ;

error_recovery:
    /* empty */
  | error_recovery error
  | error_recovery invalid_block
  | error_recovery invalid_square_brackets_block
  | error_recovery invalid_parentheses_block
  ;

rule_error_recovery:
    /* empty */
  | rule_error_recovery error
  | rule_error_recovery invalid_square_brackets_block
  | rule_error_recovery invalid_parentheses_block
  ;

%%
