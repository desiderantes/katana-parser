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
#include <math.h>
#include <stdckdint.h>
#include <stdint.h>

#include "tokenizer.h"
#include "katana.tab.h"
#include "katana.lex.h"
#include "parser.h"
#include "foundation.h"

int katana_update_location (KatanaParser *parser,
                            KATANALTYPE *loc,
                            const char *text,
                            size_t len,
                            int column,
                            int lineno) {
    int cur_line;
    int cur_col;
    if (nullptr != parser && parser->cursor_line > 0) {
        cur_line = parser->cursor_line;
        cur_col = parser->cursor_column;
    } else {
        int newlines = 0;
        for (size_t i = 0; i < len; ++i) {
            if (text[i] == '\n') {
                ++newlines;
            }
        }
        cur_line = newlines > 0 ? lineno - newlines : lineno;
        cur_col = newlines > 0 ? 1 : (column > 0 ? column : 1);
    }

    loc->first_line = cur_line;
    loc->first_column = cur_col;
    loc->last_line = cur_line;
    loc->last_column = cur_col;
    for (size_t i = 0; i < len; ++i) {
        loc->last_line = cur_line;
        loc->last_column = cur_col;
        if (text[i] == '\n') {
            ++cur_line;
            cur_col = 1;
        } else {
            ++cur_col;
        }
    }

    if (nullptr != parser && parser->cursor_line > 0) {
        parser->cursor_line = cur_line;
        parser->cursor_column = cur_col;
    }
    return cur_col;
}

static inline double katana_characters_to_double (const char *data, size_t length, bool *ok);

static inline bool katana_is_html_space (char c);

static inline char *katana_normalize_text (KatanaParser *parser, yy_size_t *length, char *origin_text, yy_size_t origin_length, int tok);

#ifdef KATANA_FLEX_DEBUG
#if KATANA_FLEX_DEBUG
static const char *katana_token_string (int tok);
#endif // #if KATANA_FLEX_DEBUG
#endif // #ifdef KATANA_FLEX_DEBUG

/**
 *  A hook function of flex, processing tokens which will be passed to bison
 *
 *  @param yylval    the medium for flex and bison
 *  @param yyscanner flex state
 *  @param tok       the type of token
 *
 *  @return the type of token
 */
int katana_tokenize (KATANASTYPE *lval,
                     [[maybe_unused]] KATANALTYPE *loc,
                     yyscan_t scanner,
                     KatanaParser *parser,
                     int tok) {
    char *origin_text = katanaget_text(scanner);
    int raw_len = katanaget_leng(scanner);
    yy_size_t orig_len = raw_len > 0 ? (yy_size_t) raw_len : 0;

    if (nullptr != parser) {
        if (tok == '{') {
            parser->brace_depth++;
        } else if (tok == '}' && parser->brace_depth > 0) {
            parser->brace_depth--;
        }
        if (tok != KATANA_CSS_WHITESPACE) {
            parser->prev_sig_token = tok;
        }
    }

    yy_size_t len = 0;

    char *text = katana_normalize_text(parser, &len, origin_text, orig_len, tok);

#ifdef KATANA_FLEX_DEBUG
#if KATANA_FLEX_DEBUG
    if (tok == KATANA_CSS_WHITESPACE) {
        katana_parser_log(parser, "【%30s】=>【%30s】: %s", "", "", katana_token_string(tok));
    } else {
        katana_parser_log(parser, "【%30s】=>【%30s】: %s", origin_text, text, katana_token_string(tok));
    }
#endif // #if KATANA_FLEX_DEBUG
#endif // #ifdef KATANA_FLEX_DEBUG
    yy_size_t length = len;
    switch (tok) {
        case KATANA_CSS_INCLUDES:
        case KATANA_CSS_DASHMATCH:
        case KATANA_CSS_BEGINSWITH:
        case KATANA_CSS_ENDSWITH:
        case KATANA_CSS_CONTAINS:
        case KATANA_CSS_COLUMN_COMBINATOR:
        case KATANA_CSS_BAD_STRING:
        case KATANA_CSS_BAD_URL:
            break;
        case KATANA_CSS_STRING:
        case KATANA_CSS_CUSTOM_IDENT:
        case KATANA_CSS_NESTED_IDENT:
        case KATANA_CSS_IDENT:
        case KATANA_CSS_NTH:

        case KATANA_CSS_HEX:
        case KATANA_CSS_IDSEL:

        case KATANA_CSS_DIMEN:
        case KATANA_CSS_INVALIDDIMEN:
        case KATANA_CSS_URI:
        case KATANA_CSS_FUNCTION:
        case KATANA_CSS_ANYFUNCTION:
        case KATANA_CSS_ISFUNCTION:
        case KATANA_CSS_WHEREFUNCTION:
        case KATANA_CSS_CUEFUNCTION:
        case KATANA_CSS_NOTFUNCTION:
        case KATANA_CSS_HASFUNCTION:
        case KATANA_CSS_SUPPORTS_SELECTOR:
        case KATANA_CSS_SUPPORTS_FONT_TECH:
        case KATANA_CSS_SUPPORTS_FONT_FORMAT:
        case KATANA_CSS_IMPORT_LAYER_FUNC:
        case KATANA_CSS_IMPORT_SUPPORTS:
        case KATANA_CSS_CONTAINER_STYLE:
        case KATANA_CSS_CALCFUNCTION:
        case KATANA_CSS_MATHFUNCTION:
        case KATANA_CSS_VARFUNCTION:
        case KATANA_CSS_IFFUNCTION:
        case KATANA_CSS_HOSTFUNCTION:
        case KATANA_CSS_HOSTCONTEXTFUNCTION:
        case KATANA_CSS_UNICODERANGE:
        case KATANA_CSS_ATKEYWORD: {
            lval->string.data = text;
            lval->string.length = length;
            lval->string.capacity = 0;
        }
        break;

        case KATANA_CSS_IMPORT_SYM:
        case KATANA_CSS_PAGE_SYM:
        case KATANA_CSS_MEDIA_SYM:
        case KATANA_CSS_SUPPORTS_SYM:
        case KATANA_CSS_LAYER_SYM:
        case KATANA_CSS_CONTAINER_SYM:
        case KATANA_CSS_SCOPE_SYM:
        case KATANA_CSS_PROPERTY_SYM:
        case KATANA_CSS_STARTING_STYLE_SYM:
        case KATANA_CSS_COUNTER_STYLE_SYM:
        case KATANA_CSS_POSITION_TRY_SYM:
        case KATANA_CSS_VIEW_TRANSITION_SYM:
        case KATANA_CSS_FONT_PALETTE_VALUES_SYM:
        case KATANA_CSS_FONT_FEATURE_VALUES_SYM:
        case KATANA_CSS_FONT_FACE_SYM:
        case KATANA_CSS_CHARSET_SYM:
        case KATANA_CSS_NAMESPACE_SYM:
        case KATANA_CSS_IMPORT_LAYER:
        case KATANA_CSS_MEDIA_LE:
        case KATANA_CSS_MEDIA_GE:
        case KATANA_CSS_OF:
        //        case KATANA_CSS_VIEWPORT_RULE_SYM:
        case KATANA_INTERNAL_DECLS_SYM:
        case KATANA_INTERNAL_DECL_SYM:
        case KATANA_INTERNAL_MEDIALIST_SYM:
        case KATANA_INTERNAL_RULE_SYM:
        case KATANA_INTERNAL_SELECTOR_SYM:
        case KATANA_INTERNAL_VALUE_SYM:
        case KATANA_INTERNAL_KEYFRAME_RULE_SYM:
        case KATANA_INTERNAL_KEYFRAME_KEY_LIST_SYM:
        case KATANA_INTERNAL_SUPPORTS_CONDITION_SYM:
        case KATANA_CSS_KEYFRAMES_SYM:
            break;
        case KATANA_CSS_SVMIN:
        case KATANA_CSS_SVMAX:
        case KATANA_CSS_LVMIN:
        case KATANA_CSS_LVMAX:
        case KATANA_CSS_DVMIN:
        case KATANA_CSS_DVMAX:
        case KATANA_CSS_CQMIN:
        case KATANA_CSS_CQMAX:
            if (length > 0)
                length--;
            [[fallthrough]];
        case KATANA_CSS_GRADS:
        case KATANA_CSS_TURNS:
        case KATANA_CSS_VMIN:
        case KATANA_CSS_VMAX:
        case KATANA_CSS_DPPX:
        case KATANA_CSS_DPCM:
        case KATANA_CSS_RCAP:
            if (length > 0)
                length--;
            [[fallthrough]];
        case KATANA_CSS_DEGS:
        case KATANA_CSS_RADS:
        case KATANA_CSS_KHERTZ:
        case KATANA_CSS_REMS:
        case KATANA_CSS_DPI:
        case KATANA_CSS_SVW:
        case KATANA_CSS_SVH:
        case KATANA_CSS_SVI:
        case KATANA_CSS_SVB:
        case KATANA_CSS_LVW:
        case KATANA_CSS_LVH:
        case KATANA_CSS_LVI:
        case KATANA_CSS_LVB:
        case KATANA_CSS_DVW:
        case KATANA_CSS_DVH:
        case KATANA_CSS_DVI:
        case KATANA_CSS_DVB:
        case KATANA_CSS_CQW:
        case KATANA_CSS_CQH:
        case KATANA_CSS_CQI:
        case KATANA_CSS_CQB:
        case KATANA_CSS_RLH:
        case KATANA_CSS_CAP:
        case KATANA_CSS_REX:
        case KATANA_CSS_RCH:
        case KATANA_CSS_RIC:
            if (length > 0)
                length--;
            [[fallthrough]];
        case KATANA_CSS_MSECS:
        case KATANA_CSS_HERTZ:
        case KATANA_CSS_EMS:
        case KATANA_CSS_EXS:
        case KATANA_CSS_CHS:
        case KATANA_CSS_PXS:
        case KATANA_CSS_CMS:
        case KATANA_CSS_MMS:
        case KATANA_CSS_INS:
        case KATANA_CSS_PTS:
        case KATANA_CSS_PCS:
        case KATANA_CSS_VW:
        case KATANA_CSS_VH:
        case KATANA_CSS_VI:
        case KATANA_CSS_VB:
        case KATANA_CSS_LH:
        case KATANA_CSS_IC:
        case KATANA_CSS_FR:
            if (length > 0)
                length--;
            [[fallthrough]];
        case KATANA_CSS_SECS:
        case KATANA_CSS_Q:
        case KATANA_CSS_X:
        case KATANA_CSS_PERCENTAGE:
            if (length > 0)
                length--;
            [[fallthrough]];
        case KATANA_CSS_FLOATTOKEN:
        case KATANA_CSS_INTEGER:
            lval->number.val = katana_characters_to_double(text, length, nullptr);
            lval->number.raw.data = text;
            lval->number.raw.length = len;
            lval->number.raw.capacity = 0;
            break;
        default:
            break;
    }

    return tok;
}

/**
 *  Format token
 *
 *  @param length
 *  @param origin_text   original text from the flex
 *  @param origin_length formatted length
 *  @param tok
 *
 *  @return normalized text
 */
static int katana_hex_digit (char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F')
        return 10 + (c - 'A');
    return -1;
}

static size_t katana_encode_utf8 (uint32_t cp, char *dst) {
    if (cp == 0 || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
        cp = 0xFFFDu;
    if (cp <= 0x7Fu) {
        dst[0] = (char) cp;
        return 1;
    }
    if (cp <= 0x7FFu) {
        dst[0] = (char) (0xC0u | (cp >> 6u));
        dst[1] = (char) (0x80u | (cp & 0x3Fu));
        return 2;
    }
    if (cp <= 0xFFFFu) {
        dst[0] = (char) (0xE0u | (cp >> 12u));
        dst[1] = (char) (0x80u | ((cp >> 6u) & 0x3Fu));
        dst[2] = (char) (0x80u | (cp & 0x3Fu));
        return 3;
    }
    dst[0] = (char) (0xF0u | (cp >> 18u));
    dst[1] = (char) (0x80u | ((cp >> 12u) & 0x3Fu));
    dst[2] = (char) (0x80u | ((cp >> 6u) & 0x3Fu));
    dst[3] = (char) (0x80u | (cp & 0x3Fu));
    return 4;
}

static char *katana_decode_css_escapes (KatanaParser *parser, char *src, yy_size_t *length, bool is_string) {
    yy_size_t len = *length;
    if (nullptr == parser || nullptr == src || len == 0 || memchr(src, '\\', len) == nullptr)
        return src;

    size_t alloc_cap = len * 2 + 1;
    char *out = katana_parser_allocate(parser, alloc_cap);
    size_t out_len = 0;

    for (yy_size_t i = 0; i < len; ++i) {
        if (src[i] != '\\') {
            out[out_len++] = src[i];
            continue;
        }
        if (i + 1 >= len) {
            if (!is_string)
                out_len += katana_encode_utf8(0xFFFDu, out + out_len);
            break;
        }
        char next = src[i + 1];
        if (is_string && next == '\n') {
            ++i;
            continue;
        }
        int d = katana_hex_digit(next);
        if (d >= 0) {
            uint32_t cp = (uint32_t) d;
            yy_size_t j = i + 2;
            int digits = 1;
            while (j < len && digits < 6) {
                int nd = katana_hex_digit(src[j]);
                if (nd < 0)
                    break;
                cp = (cp << 4u) | (uint32_t) nd;
                ++j;
                ++digits;
            }
            if (j < len && katana_is_html_space(src[j]))
                ++j;
            out_len += katana_encode_utf8(cp, out + out_len);
            i = j - 1;
        } else {
            out[out_len++] = next;
            ++i;
        }
    }
    out[out_len] = '\0';
    *length = out_len;
    return out;
}

static inline char *katana_normalize_text (KatanaParser *parser, yy_size_t *length, char *origin_text, yy_size_t origin_length, int tok) {
    char *start = origin_text;
    yy_size_t l = origin_length;
    switch (tok) {
        case KATANA_CSS_STRING:
            if (l >= 2 && start[l - 1] == start[0]) {
                l--;
            }
            if (l >= 1) {
                start++;
                l--;
            }
            start = katana_decode_css_escapes(parser, start, &l, true);
            break;
        case KATANA_CSS_HEX:
        case KATANA_CSS_IDSEL:
            if (l >= 1) {
                start++;
                l--;
            }
            if (tok == KATANA_CSS_IDSEL)
                start = katana_decode_css_escapes(parser, start, &l, false);
            break;
        case KATANA_CSS_URI:
            // "url("{w}{string}{w}")"
            // "url("{w}{url}{w}")"
            // strip "url(" and ")"
            if (l >= 5) {
                start += 4;
                l -= 5;
            }
            // strip {w}
            while (l && katana_is_html_space(*start)) {
                ++start;
                --l;
            }
            while (l && katana_is_html_space(start[l - 1]))
                --l;
            bool uri_quoted = false;
            if (l >= 2 && (*start == '"' || *start == '\'') && start[l - 1] == *start) {
                ++start;
                l -= 2;
                uri_quoted = true;
            }
            start = katana_decode_css_escapes(parser, start, &l, uri_quoted);
            break;
        case KATANA_CSS_IDENT:
        case KATANA_CSS_NESTED_IDENT:
        case KATANA_CSS_CUSTOM_IDENT:
        case KATANA_CSS_FUNCTION:
        case KATANA_CSS_ATKEYWORD:
            start = katana_decode_css_escapes(parser, start, &l, false);
            break;
        default:
            break;
    }

    *length = l;
    return start;
}

static double katana_scale_pow10 (double val, int exp10) {
    static const double kSmallPow10[23] = {
        1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7,
        1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
        1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
    };
    static const double kBinPow10[9] = {
        1e1, 1e2, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256
    };

    if (exp10 == 0)
        return val;
    if (exp10 > 350)
        return (double) INFINITY;
    if (exp10 < -350)
        return 0.0;

    if (exp10 > 0) {
        if (exp10 <= 22)
            return val * kSmallPow10[(size_t) exp10];
        unsigned u = (unsigned) exp10;
        for (size_t bit = 0; bit < 9 && u != 0; ++bit, u >>= 1u) {
            if ((u & 1u) != 0)
                val *= kBinPow10[bit];
        }
        return val;
    }

    int neg_exp = -exp10;
    if (neg_exp <= 22)
        return val / kSmallPow10[(size_t) neg_exp];
    unsigned u = (unsigned) neg_exp;
    for (size_t bit = 0; bit < 9 && u != 0; ++bit, u >>= 1u) {
        if ((u & 1u) != 0)
            val /= kBinPow10[bit];
    }
    return val;
}

double katana_characters_to_double (const char *data, size_t length, bool *ok) {
    if (nullptr == data || length == 0) {
        if (ok)
            *ok = false;
        return 0.0;
    }

    size_t i = 0;
    bool neg = false;
    if (data[i] == '-') {
        neg = true;
        ++i;
    } else if (data[i] == '+') {
        ++i;
    }

    uint64_t mant = 0;
    int exp10 = 0;
    bool has_digit = false;

    while (i < length && data[i] >= '0' && data[i] <= '9') {
        has_digit = true;
        uint64_t d = (uint64_t)(data[i] - '0');
        if (mant <= (UINT64_MAX - 9u) / 10u) {
            mant = mant * 10u + d;
        } else if (exp10 < 100000) {
            ++exp10;
        }
        ++i;
    }

    if (i < length && data[i] == '.') {
        ++i;
        while (i < length && data[i] >= '0' && data[i] <= '9') {
            has_digit = true;
            uint64_t d = (uint64_t)(data[i] - '0');
            if (mant <= (UINT64_MAX - 9u) / 10u) {
                mant = mant * 10u + d;
                if (exp10 > -100000)
                    --exp10;
            }
            ++i;
        }
    }

    if (i < length && (data[i] == 'e' || data[i] == 'E')) {
        ++i;
        bool exp_neg = false;
        if (i < length && data[i] == '-') {
            exp_neg = true;
            ++i;
        } else if (i < length && data[i] == '+') {
            ++i;
        }
        if (i >= length || data[i] < '0' || data[i] > '9') {
            if (ok)
                *ok = false;
            return 0.0;
        }
        int exp_val = 0;
        while (i < length && data[i] >= '0' && data[i] <= '9') {
            if (exp_val < 100000)
                exp_val = exp_val * 10 + (data[i] - '0');
            ++i;
        }
        exp10 += exp_neg ? -exp_val : exp_val;
    }

    if (!has_digit || i != length) {
        if (ok)
            *ok = false;
        return 0.0;
    }

    if (ok)
        *ok = true;
    if (mant == 0u)
        return neg ? -0.0 : 0.0;

    double val = katana_scale_pow10((double) mant, exp10);
    return neg ? -val : val;
}

#ifdef KATANA_FLEX_DEBUG
#if KATANA_FLEX_DEBUG
static const char *const katana_token_table[] = {
    "TOKEN_EOF", "LOWEST_PREC", "UNIMPORTANT_TOK",
    "KATANA_CSS_SGML_CD", "KATANA_CSS_WHITESPACE", "KATANA_CSS_INCLUDES",
    "KATANA_CSS_DASHMATCH", "KATANA_CSS_BEGINSWITH", "KATANA_CSS_ENDSWITH",
    "KATANA_CSS_CONTAINS", "KATANA_CSS_COLUMN_COMBINATOR",
    "KATANA_CSS_STRING", "KATANA_CSS_BAD_STRING", "KATANA_CSS_BAD_URL",
    "KATANA_CSS_IDENT", "KATANA_CSS_CUSTOM_IDENT", "KATANA_CSS_NESTED_IDENT",
    "KATANA_CSS_NTH", "KATANA_CSS_OF", "KATANA_CSS_HEX", "KATANA_CSS_IDSEL", "KATANA_CSS_IMPORT_SYM",
    "KATANA_CSS_PAGE_SYM",
    "KATANA_CSS_MEDIA_SYM", "KATANA_CSS_SUPPORTS_SYM", "KATANA_CSS_LAYER_SYM",
    "KATANA_CSS_CONTAINER_SYM", "KATANA_CSS_SCOPE_SYM", "KATANA_CSS_PROPERTY_SYM",
    "KATANA_CSS_STARTING_STYLE_SYM", "KATANA_CSS_COUNTER_STYLE_SYM",
    "KATANA_CSS_POSITION_TRY_SYM", "KATANA_CSS_VIEW_TRANSITION_SYM",
    "KATANA_CSS_FONT_PALETTE_VALUES_SYM", "KATANA_CSS_FONT_FEATURE_VALUES_SYM",
    "KATANA_CSS_FONT_FACE_SYM", "KATANA_CSS_CHARSET_SYM",
    "KATANA_CSS_NAMESPACE_SYM", "KATANA_INTERNAL_DECLS_SYM",
    "KATANA_INTERNAL_DECL_SYM",
    "KATANA_INTERNAL_MEDIALIST_SYM", "KATANA_INTERNAL_RULE_SYM",
    "KATANA_INTERNAL_SELECTOR_SYM", "KATANA_INTERNAL_VALUE_SYM",
    "KATANA_INTERNAL_KEYFRAME_RULE_SYM",
    "KATANA_INTERNAL_KEYFRAME_KEY_LIST_SYM",
    "KATANA_INTERNAL_SUPPORTS_CONDITION_SYM", "KATANA_CSS_KEYFRAMES_SYM",
    "KATANA_CSS_ATKEYWORD", "KATANA_CSS_IMPORTANT_SYM",
    "KATANA_CSS_MEDIA_NOT", "KATANA_CSS_MEDIA_ONLY", "KATANA_CSS_MEDIA_AND",
    "KATANA_CSS_MEDIA_OR", "KATANA_CSS_MEDIA_LE", "KATANA_CSS_MEDIA_GE",
    "KATANA_CSS_IMPORT_LAYER", "KATANA_CSS_IMPORT_LAYER_FUNC",
    "KATANA_CSS_IMPORT_SUPPORTS", "KATANA_CSS_CONTAINER_STYLE",
    "KATANA_CSS_SUPPORTS_NOT",
    "KATANA_CSS_SUPPORTS_AND", "KATANA_CSS_SUPPORTS_OR",
    "KATANA_CSS_SUPPORTS_SELECTOR", "KATANA_CSS_SUPPORTS_FONT_TECH",
    "KATANA_CSS_SUPPORTS_FONT_FORMAT", "KATANA_CSS_REMS",
    "KATANA_CSS_CHS", "KATANA_CSS_EMS", "KATANA_CSS_EXS",
    "KATANA_CSS_PXS", "KATANA_CSS_CMS", "KATANA_CSS_MMS", "KATANA_CSS_INS",
    "KATANA_CSS_PTS", "KATANA_CSS_PCS", "KATANA_CSS_DEGS", "KATANA_CSS_RADS",
    "KATANA_CSS_GRADS", "KATANA_CSS_TURNS", "KATANA_CSS_MSECS",
    "KATANA_CSS_SECS", "KATANA_CSS_HERTZ", "KATANA_CSS_KHERTZ",
    "KATANA_CSS_DIMEN", "KATANA_CSS_INVALIDDIMEN", "KATANA_CSS_PERCENTAGE",
    "KATANA_CSS_FLOATTOKEN", "KATANA_CSS_INTEGER", "KATANA_CSS_VW",
    "KATANA_CSS_VH", "KATANA_CSS_VMIN", "KATANA_CSS_VMAX", "KATANA_CSS_DPPX",
    "KATANA_CSS_DPI", "KATANA_CSS_DPCM", "KATANA_CSS_FR",
    "KATANA_CSS_SVMIN", "KATANA_CSS_SVMAX", "KATANA_CSS_LVMIN",
    "KATANA_CSS_LVMAX", "KATANA_CSS_DVMIN", "KATANA_CSS_DVMAX",
    "KATANA_CSS_CQMIN", "KATANA_CSS_CQMAX", "KATANA_CSS_RCAP",
    "KATANA_CSS_SVW", "KATANA_CSS_SVH", "KATANA_CSS_SVI", "KATANA_CSS_SVB",
    "KATANA_CSS_LVW", "KATANA_CSS_LVH", "KATANA_CSS_LVI", "KATANA_CSS_LVB",
    "KATANA_CSS_DVW", "KATANA_CSS_DVH", "KATANA_CSS_DVI", "KATANA_CSS_DVB",
    "KATANA_CSS_CQW", "KATANA_CSS_CQH", "KATANA_CSS_CQI", "KATANA_CSS_CQB",
    "KATANA_CSS_RLH", "KATANA_CSS_CAP", "KATANA_CSS_REX", "KATANA_CSS_RCH",
    "KATANA_CSS_RIC", "KATANA_CSS_VI", "KATANA_CSS_VB", "KATANA_CSS_LH",
    "KATANA_CSS_IC", "KATANA_CSS_Q", "KATANA_CSS_X", "KATANA_CSS_URI",
    "KATANA_CSS_FUNCTION", "KATANA_CSS_ANYFUNCTION",
    "KATANA_CSS_ISFUNCTION", "KATANA_CSS_WHEREFUNCTION",
    "KATANA_CSS_CUEFUNCTION", "KATANA_CSS_NOTFUNCTION",
    "KATANA_CSS_HASFUNCTION",
    "KATANA_CSS_CALCFUNCTION", "KATANA_CSS_MATHFUNCTION",
    "KATANA_CSS_VARFUNCTION", "KATANA_CSS_IFFUNCTION",
    "KATANA_CSS_HOSTFUNCTION",
    "KATANA_CSS_HOSTCONTEXTFUNCTION", "KATANA_CSS_UNICODERANGE"
};

static const char *katana_token_string (int tok) {
    static constexpr size_t table_len = sizeof(katana_token_table) / sizeof(katana_token_table[0]);
    if (tok == 0) {
        return katana_token_table[0];
    }
    if (tok > 257) {
        size_t idx = (size_t)(tok - 257);
        if (idx < table_len) {
            return katana_token_table[idx];
        }
        return "UNKNOWN_TOK";
    }
    static thread_local char buf[2];
    buf[0] = (char) tok;
    buf[1] = '\0';
    return buf;
}
#endif // #if KATANA_FLEX_DEBUG
#endif // #ifdef KATANA_FLEX_DEBUG

inline bool katana_is_html_space (char c) {
    return c <= ' ' && (c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f');
}

//inline int katana_to_ascii_hex_value(char c)
//{
//    //    ASSERT(isASCIIHexDigit(c));
//    return c < 'A' ? c - '0' : (c - 'A' + 10) & 0xF;
//}

//inline bool katana_is_ascii_hex_digit(char c)
//{
//    return (c >= '0' && c <= '9') || ((c | 0x20) >= 'a' && (c | 0x20) <= 'f');
//}
