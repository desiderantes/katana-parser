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

#include "selector.h"
#include <limits.h>
#include <string.h>
#include <assert.h>

static KatanaPseudoType name_to_pseudo_type (const char *name, bool hasArguments);

static int katana_clamp_i64_to_int (int64_t v) {
    if (v > INT_MAX)
        return INT_MAX;
    if (v < INT_MIN)
        return INT_MIN;
    return (int) v;
}

static void katana_selector_parse_nth (KatanaSelector *selector) {
    if (nullptr == selector || nullptr == selector->data || nullptr == selector->data->argument)
        return;

    const char *p = selector->data->argument;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f')
        ++p;

    if (katana_ascii_strcasecmp(p, "odd") == 0) {
        selector->data->bits.nth.a = 2;
        selector->data->bits.nth.b = 1;
        return;
    }
    if (katana_ascii_strcasecmp(p, "even") == 0) {
        selector->data->bits.nth.a = 2;
        selector->data->bits.nth.b = 0;
        return;
    }

    int64_t sign = 1;
    if (*p == '+') {
        ++p;
    } else if (*p == '-') {
        sign = -1;
        ++p;
    }

    bool has_digits = false;
    int64_t num = 0;
    while (*p >= '0' && *p <= '9') {
        has_digits = true;
        if (num <= INT_MAX)
            num = num * 10 + (*p - '0');
        ++p;
    }

    if (*p != 'n' && *p != 'N') {
        selector->data->bits.nth.a = 0;
        selector->data->bits.nth.b = katana_clamp_i64_to_int(sign * num);
        return;
    }

    int64_t a = has_digits ? (sign * num) : sign;
    ++p;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f')
        ++p;

    int64_t b = 0;
    if (*p == '+' || *p == '-') {
        int64_t b_sign = (*p == '-') ? -1 : 1;
        ++p;
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f')
            ++p;
        int64_t b_num = 0;
        while (*p >= '0' && *p <= '9') {
            if (b_num <= INT_MAX)
                b_num = b_num * 10 + (*p - '0');
            ++p;
        }
        b = b_sign * b_num;
    }

    selector->data->bits.nth.a = katana_clamp_i64_to_int(a);
    selector->data->bits.nth.b = katana_clamp_i64_to_int(b);
}

bool katana_selector_crosses_tree_scopes ([[maybe_unused]] const KatanaSelector *selector) {
    return false;
}

// bool katana_is_attribute_selector(const KatanaSelector* selector)
// {
//     return selector->match == KatanaSelectorMatchAttributeExact
//     || selector->match == KatanaSelectorMatchAttributeSet
//     || selector->match == KatanaSelectorMatchAttributeList
//     || selector->match == KatanaSelectorMatchAttributeHyphen
//     || selector->match == KatanaSelectorMatchAttributeContain
//     || selector->match == KatanaSelectorMatchAttributeBegin
//     || selector->match == KatanaSelectorMatchAttributeEnd;
// }

static KatanaPseudoType katana_parse_pseudo_type (const char *name, bool hasArguments) {
    KatanaPseudoType pseudoType = name_to_pseudo_type(name, hasArguments);
    if (pseudoType != KatanaPseudoUnknown)
        return pseudoType;

    if (katana_string_has_prefix(name, "-webkit-"))
        return KatanaPseudoWebKitCustomElement;

    return KatanaPseudoUnknown;
}

void katana_selector_extract_pseudo_type (KatanaSelector *selector) {
    if (selector->pseudo == KatanaPseudoNotParsed)
        selector->pseudo = KatanaPseudoUnknown;

    if (selector->match != KatanaSelectorMatchPseudoClass && selector->match != KatanaSelectorMatchPseudoElement &&
        selector->match != KatanaSelectorMatchPagePseudoClass)
        return;
    bool hasArguments = (nullptr != selector->data->argument) || (nullptr != selector->data->selectors);
    selector->pseudo = katana_parse_pseudo_type(selector->data->value, hasArguments);

    bool element = false; // pseudo-element
    bool compat = false; // single colon compatbility mode
    bool isPagePseudoClass = false; // Page pseudo-class

    switch (selector->pseudo) {
        case KatanaPseudoAfter:
        case KatanaPseudoBefore:
        case KatanaPseudoFirstLetter:
        case KatanaPseudoFirstLine:
            compat = true;
            [[fallthrough]];
        case KatanaPseudoBackdrop:
        case KatanaPseudoCue:
        case KatanaPseudoResizer:
        case KatanaPseudoScrollbar:
        case KatanaPseudoScrollbarCorner:
        case KatanaPseudoScrollbarButton:
        case KatanaPseudoScrollbarThumb:
        case KatanaPseudoScrollbarTrack:
        case KatanaPseudoScrollbarTrackPiece:
        case KatanaPseudoSelection:
        case KatanaPseudoWebKitCustomElement:
        case KatanaPseudoContent:
        case KatanaPseudoShadow:
        case KatanaPseudoPlaceholder:
        case KatanaPseudoMarker:
        case KatanaPseudoFileSelectorButton:
        case KatanaPseudoTargetText:
        case KatanaPseudoPart:
        case KatanaPseudoSlotted:
        case KatanaPseudoHighlight:
        case KatanaPseudoViewTransition:
        case KatanaPseudoViewTransitionGroup:
        case KatanaPseudoViewTransitionImagePair:
        case KatanaPseudoViewTransitionOld:
        case KatanaPseudoViewTransitionNew:
            element = true;
            break;
        case KatanaPseudoUnknown:
        case KatanaPseudoEmpty:
        case KatanaPseudoFirstChild:
        case KatanaPseudoFirstOfType:
        case KatanaPseudoLastChild:
        case KatanaPseudoLastOfType:
        case KatanaPseudoOnlyChild:
        case KatanaPseudoOnlyOfType:
        case KatanaPseudoNthChild:
        case KatanaPseudoNthOfType:
        case KatanaPseudoNthLastChild:
        case KatanaPseudoNthLastOfType:
        case KatanaPseudoLink:
        case KatanaPseudoVisited:
        case KatanaPseudoAny:
        case KatanaPseudoIs:
        case KatanaPseudoWhere:
        case KatanaPseudoHas:
        case KatanaPseudoFocusVisible:
        case KatanaPseudoFocusWithin:
        case KatanaPseudoPlaceholderShown:
        case KatanaPseudoUserValid:
        case KatanaPseudoUserInvalid:
        case KatanaPseudoModal:
        case KatanaPseudoPopoverOpen:
        case KatanaPseudoDefined:
        case KatanaPseudoBlank:
        case KatanaPseudoLocalLink:
        case KatanaPseudoTargetWithin:
        case KatanaPseudoCurrent:
        case KatanaPseudoPlaying:
        case KatanaPseudoPaused:
        case KatanaPseudoMuted:
        case KatanaPseudoBuffering:
        case KatanaPseudoStalled:
        case KatanaPseudoOpen:
        case KatanaPseudoClosed:
        case KatanaPseudoDir:
        case KatanaPseudoState:
        case KatanaPseudoAnyLink:
        case KatanaPseudoAutofill:
        case KatanaPseudoHover:
        case KatanaPseudoDrag:
        case KatanaPseudoFocus:
        case KatanaPseudoActive:
        case KatanaPseudoChecked:
        case KatanaPseudoEnabled:
        case KatanaPseudoFullPageMedia:
        case KatanaPseudoDefault:
        case KatanaPseudoDisabled:
        case KatanaPseudoOptional:
        case KatanaPseudoRequired:
        case KatanaPseudoReadOnly:
        case KatanaPseudoReadWrite:
        case KatanaPseudoScope:
        case KatanaPseudoValid:
        case KatanaPseudoInvalid:
        case KatanaPseudoIndeterminate:
        case KatanaPseudoTarget:
        case KatanaPseudoLang:
        case KatanaPseudoNot:
        case KatanaPseudoRoot:
        case KatanaPseudoWindowInactive:
        case KatanaPseudoCornerPresent:
        case KatanaPseudoDecrement:
        case KatanaPseudoIncrement:
        case KatanaPseudoHorizontal:
        case KatanaPseudoVertical:
        case KatanaPseudoStart:
        case KatanaPseudoEnd:
        case KatanaPseudoDoubleButton:
        case KatanaPseudoSingleButton:
        case KatanaPseudoNoButton:
        case KatanaPseudoNotParsed:
        case KatanaPseudoFullScreen:
        case KatanaPseudoFullScreenDocument:
        case KatanaPseudoFullScreenAncestor:
        case KatanaPseudoInRange:
        case KatanaPseudoOutOfRange:
        case KatanaPseudoFutureCue:
        case KatanaPseudoPastCue:
        case KatanaPseudoHost:
        case KatanaPseudoHostContext:
        case KatanaPseudoUnresolved:
        case KatanaPseudoSpatialNavigationFocus:
        case KatanaPseudoListBox:
            break;
        case KatanaPseudoFirstPage:
        case KatanaPseudoLeftPage:
        case KatanaPseudoRightPage:
            isPagePseudoClass = true;
            break;
    }

    bool matchPagePseudoClass = (selector->match == KatanaSelectorMatchPagePseudoClass);
    if (matchPagePseudoClass != isPagePseudoClass)
        selector->pseudo = KatanaPseudoUnknown;
    else if (selector->match == KatanaSelectorMatchPseudoClass && element) {
        if (!compat)
            selector->pseudo = KatanaPseudoUnknown;
        else
            selector->match = KatanaSelectorMatchPseudoElement;
    } else if (selector->match == KatanaSelectorMatchPseudoElement && !element)
        selector->pseudo = KatanaPseudoUnknown;

    if (selector->pseudo == KatanaPseudoNthChild ||
        selector->pseudo == KatanaPseudoNthLastChild ||
        selector->pseudo == KatanaPseudoNthOfType ||
        selector->pseudo == KatanaPseudoNthLastOfType) {
        katana_selector_parse_nth(selector);
    }
}

bool katana_selector_matches_pseudo_element (KatanaSelector *selector) {
    if (selector->pseudo == KatanaPseudoUnknown)
        katana_selector_extract_pseudo_type(selector);
    return selector->match == KatanaSelectorMatchPseudoElement;
}

bool katana_selector_is_custom_pseudo_element (KatanaSelector *selector) {
    return selector->match == KatanaSelectorMatchPseudoElement && selector->pseudo == KatanaPseudoWebKitCustomElement;
}

bool katana_selector_is_direct_adjacent (KatanaSelector *selector) {
    return selector->relation == KatanaSelectorRelationDirectAdjacent || selector->relation ==
           KatanaSelectorRelationIndirectAdjacent;
}

bool katana_selector_is_adjacent (KatanaSelector *selector) {
    return selector->relation == KatanaSelectorRelationDirectAdjacent;
}

bool katana_selector_is_shadow (KatanaSelector *selector) {
    return selector->relation == KatanaSelectorRelationShadowPseudo || selector->relation ==
           KatanaSelectorRelationShadowDeep;
}

bool katana_selector_is_sibling (KatanaSelector *selector) {
    katana_selector_extract_pseudo_type(selector);

    KatanaPseudoType type = selector->pseudo;
    return selector->relation == KatanaSelectorRelationDirectAdjacent
           || selector->relation == KatanaSelectorRelationIndirectAdjacent
           || type == KatanaPseudoEmpty
           || type == KatanaPseudoFirstChild
           || type == KatanaPseudoFirstOfType
           || type == KatanaPseudoLastChild
           || type == KatanaPseudoLastOfType
           || type == KatanaPseudoOnlyChild
           || type == KatanaPseudoOnlyOfType
           || type == KatanaPseudoNthChild
           || type == KatanaPseudoNthOfType
           || type == KatanaPseudoNthLastChild
           || type == KatanaPseudoNthLastOfType;
}

bool katana_selector_is_attribute (const KatanaSelector *selector) {
    return selector->match >= KatanaSelectorMatchFirstAttribute &&
           selector->match <= KatanaSelectorMatchAttributeEnd;
}

bool katana_selector_is_content_pseudo_element (KatanaSelector *selector) {
    katana_selector_extract_pseudo_type(selector);
    return selector->match == KatanaSelectorMatchPseudoElement && selector->pseudo == KatanaPseudoContent;
}

bool katana_selector_is_shadow_pseudo_element (KatanaSelector *selector) {
    return selector->match == KatanaSelectorMatchPseudoElement
           && selector->pseudo == KatanaPseudoShadow;
}

bool katana_selector_is_host_pseudo_class (KatanaSelector *selector) {
    return selector->match == KatanaSelectorMatchPseudoClass && (
               selector->pseudo == KatanaPseudoHost || selector->pseudo == KatanaPseudoHostContext);
}

bool katana_selector_is_tree_boundary_crossing (KatanaSelector *selector) {
    katana_selector_extract_pseudo_type(selector);
    return selector->match == KatanaSelectorMatchPseudoClass && (
               selector->pseudo == KatanaPseudoHost || selector->pseudo == KatanaPseudoHostContext);
}

bool katana_selector_is_insertion_point_crossing (KatanaSelector *selector) {
    katana_selector_extract_pseudo_type(selector);
    return (selector->match == KatanaSelectorMatchPseudoClass && selector->pseudo == KatanaPseudoHostContext)
           || (selector->match == KatanaSelectorMatchPseudoElement && selector->pseudo == KatanaPseudoContent);
}

static KatanaParserString *katana_build_relation_selector_string (KatanaParser *parser, const char *relation,
                                                                  KatanaParserString *string, KatanaParserString *next,
                                                                  KatanaSelector *tagHistory) {
    if (nullptr != relation) {
        katana_string_prepend_characters(parser, relation, string);
    }

    if (nullptr != next) {
        katana_string_append_string(parser, next, string);
    }

    KatanaParserString *result = katana_selector_to_string(parser, tagHistory, (KatanaParserString *) string);
    katana_parser_deallocate(parser, (void *) string->data);
    katana_parser_deallocate(parser, (void *) string);
    return result;
}

static bool katana_cstr_ends_with_paren (const char *s) {
    if (nullptr == s)
        return false;
    size_t len = strlen(s);
    return len > 0 && s[len - 1] == '(';
}

static void katana_append_selector_list_args (KatanaParser *parser,
                                              const KatanaArray *sels,
                                              KatanaParserString *string) {
    for (size_t i = 0; i < sels->length; ++i) {
        KatanaParserString *str = katana_selector_to_string(parser, sels->data[i], nullptr);
        if (nullptr != str) {
            katana_string_append_string(parser, str, string);
            katana_parser_deallocate(parser, (void *) str->data);
            katana_parser_deallocate(parser, (void *) str);
        }
        if (i + 1 < sels->length) {
            katana_string_append_characters(parser, ", ", string);
        }
    }
    katana_string_append_char(parser, ')', string);
}

static void katana_append_pseudo_args (KatanaParser *parser,
                                       const KatanaSelector *cs,
                                       KatanaParserString *string) {
    if (nullptr == cs->data)
        return;
    if (nullptr != cs->data->argument && nullptr != cs->data->selectors) {
        katana_string_append_characters(parser, cs->data->argument, string);
        katana_string_append_characters(parser, " of ", string);
        katana_append_selector_list_args(parser, cs->data->selectors, string);
    } else if (nullptr != cs->data->selectors) {
        katana_append_selector_list_args(parser, cs->data->selectors, string);
    } else if (nullptr != cs->data->argument) {
        katana_string_append_characters(parser, cs->data->argument, string);
        katana_string_append_char(parser, ')', string);
    } else if (katana_cstr_ends_with_paren(cs->data->value)) {
        katana_string_append_char(parser, ')', string);
    }
}

KatanaParserString *
katana_selector_to_string (KatanaParser *parser, KatanaSelector *selector, KatanaParserString *next) {
    if (nullptr == selector)
        return nullptr;

    KatanaParserString *string = katana_parser_allocate(parser, sizeof(KatanaParserString));
    katana_string_init(parser, string);

    bool tag_is_implicit = true;

    if (selector->match == KatanaSelectorMatchTag && tag_is_implicit &&
        nullptr != selector->tag && nullptr != selector->tag->local) {
        if (nullptr != selector->tag->prefix) {
            if (strcmp(selector->tag->prefix, "*") == 0)
                katana_string_append_char(parser, '*', string);
            else if (selector->tag->prefix[0] != '\0')
                katana_string_append_css_ident(parser, selector->tag->prefix, string);
            katana_string_append_characters(parser, "|", string);
        }
        if (strcmp(selector->tag->local, "*") == 0)
            katana_string_append_char(parser, '*', string);
        else
            katana_string_append_css_ident(parser, selector->tag->local, string);
    }

    const KatanaSelector *cs = selector;

    while (true) {
        if (cs->match == KatanaSelectorMatchNesting) {
            katana_string_append_characters(parser, "&", string);
        } else if (cs->match == KatanaSelectorMatchId) {
            katana_string_append_characters(parser, "#", string);
            if (nullptr != cs->data && nullptr != cs->data->value)
                katana_string_append_css_ident(parser, cs->data->value, string);
        } else if (cs->match == KatanaSelectorMatchClass) {
            katana_string_append_characters(parser, ".", string);
            if (nullptr != cs->data && nullptr != cs->data->value)
                katana_string_append_css_ident(parser, cs->data->value, string);
        } else if (cs->match == KatanaSelectorMatchPseudoClass || cs->match == KatanaSelectorMatchPagePseudoClass) {
            katana_string_append_characters(parser, ":", string);
            if (nullptr != cs->data && nullptr != cs->data->value)
                katana_string_append_characters(parser, cs->data->value, string);
            katana_append_pseudo_args(parser, cs, string);
        } else if (cs->match == KatanaSelectorMatchPseudoElement) {
            katana_string_append_characters(parser, "::", string);
            if (nullptr != cs->data && nullptr != cs->data->value)
                katana_string_append_characters(parser, cs->data->value, string);
            katana_append_pseudo_args(parser, cs, string);
        } else if (katana_selector_is_attribute(cs) && nullptr != cs->data && nullptr != cs->data->attribute) {
            katana_string_append_characters(parser, "[", string);
            if (nullptr != cs->data->attribute->prefix) {
                if (strcmp(cs->data->attribute->prefix, "*") == 0)
                    katana_string_append_char(parser, '*', string);
                else if (cs->data->attribute->prefix[0] != '\0')
                    katana_string_append_css_ident(parser, cs->data->attribute->prefix, string);
                katana_string_append_characters(parser, "|", string);
            }
            if (nullptr != cs->data->attribute->local)
                katana_string_append_css_ident(parser, cs->data->attribute->local, string);
            switch (cs->match) {
                case KatanaSelectorMatchAttributeExact:
                    katana_string_append_characters(parser, "=", string);
                    break;
                case KatanaSelectorMatchAttributeSet:
                    katana_string_append_characters(parser, "]", string);
                    break;
                case KatanaSelectorMatchAttributeList:
                    katana_string_append_characters(parser, "~=", string);
                    break;
                case KatanaSelectorMatchAttributeHyphen:
                    katana_string_append_characters(parser, "|=", string);
                    break;
                case KatanaSelectorMatchAttributeBegin:
                    katana_string_append_characters(parser, "^=", string);
                    break;
                case KatanaSelectorMatchAttributeEnd:
                    katana_string_append_characters(parser, "$=", string);
                    break;
                case KatanaSelectorMatchAttributeContain:
                    katana_string_append_characters(parser, "*=", string);
                    break;
                default:
                    break;
            }
            if (cs->match != KatanaSelectorMatchAttributeSet) {
                katana_string_append_css_string(parser, cs->data->value, string);
                if (cs->data->bits.attributeMatchType == KatanaAttributeMatchTypeCaseInsensitive)
                    katana_string_append_characters(parser, " i", string);
                else if (cs->data->bits.attributeMatchType == KatanaAttributeMatchTypeCaseSensitiveExplicit)
                    katana_string_append_characters(parser, " s", string);
                katana_string_append_characters(parser, "]", string);
            }
        }
        if (cs->relation != KatanaSelectorRelationSubSelector || !cs->tagHistory)
            break;
        cs = cs->tagHistory;
    }

    KatanaSelector *tagHistory = cs->tagHistory;

    if (nullptr != tagHistory) {
        switch (cs->relation) {
            case KatanaSelectorRelationDescendant: {
                return katana_build_relation_selector_string(parser, " ", string, next, tagHistory);
            }
            case KatanaSelectorRelationChild: {
                return katana_build_relation_selector_string(parser, " > ", string, next, tagHistory);
            }
            case KatanaSelectorRelationShadowDeep: {
                return katana_build_relation_selector_string(parser, " /deep/ ", string, next, tagHistory);
            }
            case KatanaSelectorRelationDirectAdjacent: {
                return katana_build_relation_selector_string(parser, " + ", string, next, tagHistory);
            }
            case KatanaSelectorRelationIndirectAdjacent: {
                return katana_build_relation_selector_string(parser, " ~ ", string, next, tagHistory);
            }
            case KatanaSelectorRelationSubSelector: {
                return nullptr;
            }
            case KatanaSelectorRelationShadowPseudo: {
                return katana_build_relation_selector_string(parser, nullptr, string, next, tagHistory);
            }
            case KatanaSelectorRelationColumn: {
                return katana_build_relation_selector_string(parser, " || ", string, next, tagHistory);
            }
        }
    } else {
        switch (cs->relation) {
            case KatanaSelectorRelationChild:
                katana_string_prepend_characters(parser, "> ", string);
                break;
            case KatanaSelectorRelationDirectAdjacent:
                katana_string_prepend_characters(parser, "+ ", string);
                break;
            case KatanaSelectorRelationIndirectAdjacent:
                katana_string_prepend_characters(parser, "~ ", string);
                break;
            case KatanaSelectorRelationShadowDeep:
                katana_string_prepend_characters(parser, "/deep/ ", string);
                break;
            case KatanaSelectorRelationColumn:
                katana_string_prepend_characters(parser, "|| ", string);
                break;
            default:
                break;
        }
    }

    if (nullptr != next) {
        katana_string_append_string(parser, (KatanaParserString *) next, string);
    }

    return (KatanaParserString *) string;
}

static unsigned katana_add_specificity (unsigned a, unsigned b) {
    unsigned ids = ((a >> 16u) & 0xffu) + ((b >> 16u) & 0xffu);
    unsigned classes = ((a >> 8u) & 0xffu) + ((b >> 8u) & 0xffu);
    unsigned elements = (a & 0xffu) + (b & 0xffu);
    if (ids > 0xffu)
        ids = 0xffu;
    if (classes > 0xffu)
        classes = 0xffu;
    if (elements > 0xffu)
        elements = 0xffu;
    return (ids << 16u) | (classes << 8u) | elements;
}

static unsigned katana_max_selector_specificity (const KatanaArray *sels) {
    unsigned max_sp = 0;
    for (size_t i = 0; i < sels->length; ++i) {
        unsigned sp = katana_calc_specificity_for_selector(sels->data[i]);
        if (sp > max_sp)
            max_sp = sp;
    }
    return max_sp;
}

static unsigned calc_specificity_for_one_selector (const KatanaSelector *selector) {
    if (nullptr == selector) {
        return 0;
    }

    switch (selector->match) {
        case KatanaSelectorMatchId:
            return 0x10000;

        case KatanaSelectorMatchPseudoClass:
            if (selector->pseudo == KatanaPseudoWhere)
                return 0;
            if ((selector->pseudo == KatanaPseudoIs ||
                 selector->pseudo == KatanaPseudoNot ||
                 selector->pseudo == KatanaPseudoAny ||
                 selector->pseudo == KatanaPseudoHas) &&
                selector->data && selector->data->selectors) {
                return katana_max_selector_specificity(selector->data->selectors);
            }
            if ((selector->pseudo == KatanaPseudoHost ||
                 selector->pseudo == KatanaPseudoHostContext ||
                 selector->pseudo == KatanaPseudoNthChild ||
                 selector->pseudo == KatanaPseudoNthLastChild) &&
                selector->data && selector->data->selectors) {
                return katana_add_specificity(0x100, katana_max_selector_specificity(selector->data->selectors));
            }
            return 0x100;
        case KatanaSelectorMatchAttributeExact:
        case KatanaSelectorMatchClass:
        case KatanaSelectorMatchAttributeSet:
        case KatanaSelectorMatchAttributeList:
        case KatanaSelectorMatchAttributeHyphen:
        case KatanaSelectorMatchAttributeContain:
        case KatanaSelectorMatchAttributeBegin:
        case KatanaSelectorMatchAttributeEnd:
            return 0x100;

        case KatanaSelectorMatchPseudoElement:
            if (selector->pseudo == KatanaPseudoSlotted &&
                selector->data && selector->data->selectors) {
                return katana_add_specificity(1, katana_max_selector_specificity(selector->data->selectors));
            }
            return 1;

        case KatanaSelectorMatchTag:
            if (nullptr == selector->tag || nullptr == selector->tag->local)
                return 0;
            return katana_ascii_strcasecmp(selector->tag->local, "*") != 0 ? 1 : 0;
        case KatanaSelectorMatchUnknown:
        case KatanaSelectorMatchPagePseudoClass:
        case KatanaSelectorMatchNesting:
            return 0;
    }

    return 0;
}

unsigned katana_calc_specificity_for_selector (const KatanaSelector *selector) {
    if (nullptr == selector) {
        return 0;
    }

    unsigned total = 0;
    for (const KatanaSelector *next = selector; next; next = next->tagHistory) {
        total = katana_add_specificity(total, calc_specificity_for_one_selector(next));
    }
    return total;
}

// Could be made smaller and faster by replacing pointer with an
// offset into a string buffer and making the bit fields smaller but
// that could not be maintained by hand.
typedef struct {
    const char *string;
    unsigned type: 8;
} KatanaNameToPseudoStruct;

// These tables should be kept sorted.
static const KatanaNameToPseudoStruct kPseudoTypeWithoutArgumentsMap[] = {
    {"-internal-list-box", KatanaPseudoListBox},
    {"-internal-media-controls-cast-button", KatanaPseudoWebKitCustomElement},
    {"-internal-media-controls-overlay-cast-button", KatanaPseudoWebKitCustomElement},
    {"-internal-spatial-navigation-focus", KatanaPseudoSpatialNavigationFocus},
    {"-webkit-any-link", KatanaPseudoAnyLink},
    {"-webkit-autofill", KatanaPseudoAutofill},
    {"-webkit-drag", KatanaPseudoDrag},
    {"-webkit-full-page-media", KatanaPseudoFullPageMedia},
    {"-webkit-full-screen", KatanaPseudoFullScreen},
    {"-webkit-full-screen-ancestor", KatanaPseudoFullScreenAncestor},
    {"-webkit-full-screen-document", KatanaPseudoFullScreenDocument},
    {"-webkit-resizer", KatanaPseudoResizer},
    {"-webkit-scrollbar", KatanaPseudoScrollbar},
    {"-webkit-scrollbar-button", KatanaPseudoScrollbarButton},
    {"-webkit-scrollbar-corner", KatanaPseudoScrollbarCorner},
    {"-webkit-scrollbar-thumb", KatanaPseudoScrollbarThumb},
    {"-webkit-scrollbar-track", KatanaPseudoScrollbarTrack},
    {"-webkit-scrollbar-track-piece", KatanaPseudoScrollbarTrackPiece},
    {"active", KatanaPseudoActive},
    {"after", KatanaPseudoAfter},
    {"any-link", KatanaPseudoAnyLink},
    {"autofill", KatanaPseudoAutofill},
    {"backdrop", KatanaPseudoBackdrop},
    {"before", KatanaPseudoBefore},
    {"blank", KatanaPseudoBlank},
    {"buffering", KatanaPseudoBuffering},
    {"checked", KatanaPseudoChecked},
    {"closed", KatanaPseudoClosed},
    {"content", KatanaPseudoContent},
    {"corner-present", KatanaPseudoCornerPresent},
    {"cue", KatanaPseudoWebKitCustomElement},
    {"current", KatanaPseudoCurrent},
    {"decrement", KatanaPseudoDecrement},
    {"default", KatanaPseudoDefault},
    {"defined", KatanaPseudoDefined},
    {"disabled", KatanaPseudoDisabled},
    {"double-button", KatanaPseudoDoubleButton},
    {"empty", KatanaPseudoEmpty},
    {"enabled", KatanaPseudoEnabled},
    {"end", KatanaPseudoEnd},
    {"file-selector-button", KatanaPseudoFileSelectorButton},
    {"first", KatanaPseudoFirstPage},
    {"first-child", KatanaPseudoFirstChild},
    {"first-letter", KatanaPseudoFirstLetter},
    {"first-line", KatanaPseudoFirstLine},
    {"first-of-type", KatanaPseudoFirstOfType},
    {"focus", KatanaPseudoFocus},
    {"focus-visible", KatanaPseudoFocusVisible},
    {"focus-within", KatanaPseudoFocusWithin},
    {"fullscreen", KatanaPseudoFullScreen},
    {"future", KatanaPseudoFutureCue},
    {"horizontal", KatanaPseudoHorizontal},
    {"host", KatanaPseudoHost},
    {"hover", KatanaPseudoHover},
    {"in-range", KatanaPseudoInRange},
    {"increment", KatanaPseudoIncrement},
    {"indeterminate", KatanaPseudoIndeterminate},
    {"invalid", KatanaPseudoInvalid},
    {"last-child", KatanaPseudoLastChild},
    {"last-of-type", KatanaPseudoLastOfType},
    {"left", KatanaPseudoLeftPage},
    {"link", KatanaPseudoLink},
    {"local-link", KatanaPseudoLocalLink},
    {"marker", KatanaPseudoMarker},
    {"modal", KatanaPseudoModal},
    {"muted", KatanaPseudoMuted},
    {"no-button", KatanaPseudoNoButton},
    {"only-child", KatanaPseudoOnlyChild},
    {"only-of-type", KatanaPseudoOnlyOfType},
    {"open", KatanaPseudoOpen},
    {"optional", KatanaPseudoOptional},
    {"out-of-range", KatanaPseudoOutOfRange},
    {"past", KatanaPseudoPastCue},
    {"paused", KatanaPseudoPaused},
    {"placeholder", KatanaPseudoPlaceholder},
    {"placeholder-shown", KatanaPseudoPlaceholderShown},
    {"playing", KatanaPseudoPlaying},
    {"popover-open", KatanaPseudoPopoverOpen},
    {"read-only", KatanaPseudoReadOnly},
    {"read-write", KatanaPseudoReadWrite},
    {"required", KatanaPseudoRequired},
    {"right", KatanaPseudoRightPage},
    {"root", KatanaPseudoRoot},
    {"scope", KatanaPseudoScope},
    {"selection", KatanaPseudoSelection},
    {"shadow", KatanaPseudoShadow},
    {"single-button", KatanaPseudoSingleButton},
    {"stalled", KatanaPseudoStalled},
    {"start", KatanaPseudoStart},
    {"target", KatanaPseudoTarget},
    {"target-text", KatanaPseudoTargetText},
    {"target-within", KatanaPseudoTargetWithin},
    {"unresolved", KatanaPseudoUnresolved},
    {"user-invalid", KatanaPseudoUserInvalid},
    {"user-valid", KatanaPseudoUserValid},
    {"valid", KatanaPseudoValid},
    {"vertical", KatanaPseudoVertical},
    {"view-transition", KatanaPseudoViewTransition},
    {"visited", KatanaPseudoVisited},
    {"window-inactive", KatanaPseudoWindowInactive},
};

static const KatanaNameToPseudoStruct kPseudoTypeWithArgumentsMap[] = {
    {"-webkit-any(", KatanaPseudoAny},
    {"any(", KatanaPseudoAny},
    {"cue(", KatanaPseudoCue},
    {"dir(", KatanaPseudoDir},
    {"has(", KatanaPseudoHas},
    {"highlight(", KatanaPseudoHighlight},
    {"host(", KatanaPseudoHost},
    {"host-context(", KatanaPseudoHostContext},
    {"is(", KatanaPseudoIs},
    {"lang(", KatanaPseudoLang},
    {"not(", KatanaPseudoNot},
    {"nth-child(", KatanaPseudoNthChild},
    {"nth-last-child(", KatanaPseudoNthLastChild},
    {"nth-last-of-type(", KatanaPseudoNthLastOfType},
    {"nth-of-type(", KatanaPseudoNthOfType},
    {"part(", KatanaPseudoPart},
    {"slotted(", KatanaPseudoSlotted},
    {"state(", KatanaPseudoState},
    {"view-transition-group(", KatanaPseudoViewTransitionGroup},
    {"view-transition-image-pair(", KatanaPseudoViewTransitionImagePair},
    {"view-transition-new(", KatanaPseudoViewTransitionNew},
    {"view-transition-old(", KatanaPseudoViewTransitionOld},
    {"where(", KatanaPseudoWhere},
};

static const KatanaNameToPseudoStruct *lower_bound (const KatanaNameToPseudoStruct *map,
                                                    size_t count, const char *key);

static KatanaPseudoType name_to_pseudo_type (const char *name, bool hasArguments) {
    if (nullptr == name)
        return KatanaPseudoUnknown;

    const KatanaNameToPseudoStruct *pseudoTypeMap;
    size_t count;

    if (hasArguments) {
        pseudoTypeMap = kPseudoTypeWithArgumentsMap;
        count = sizeof(kPseudoTypeWithArgumentsMap) / sizeof(KatanaNameToPseudoStruct);
    } else {
        pseudoTypeMap = kPseudoTypeWithoutArgumentsMap;
        count = sizeof(kPseudoTypeWithoutArgumentsMap) / sizeof(KatanaNameToPseudoStruct);
    }

    const KatanaNameToPseudoStruct *match = lower_bound(pseudoTypeMap, count, name);
    if (match == (pseudoTypeMap + count)
        || 0 != katana_ascii_strcasecmp(match->string, name))
        return KatanaPseudoUnknown;

    return match->type;
}

static const KatanaNameToPseudoStruct *lower_bound (const KatanaNameToPseudoStruct *array,
                                                    size_t size, const char *key) {
    const KatanaNameToPseudoStruct *it;
    const KatanaNameToPseudoStruct *first = array;
    size_t count = size, step;
    while (count > 0) {
        it = first;
        step = count / 2;
        it += step;
        if (katana_ascii_strcasecmp(it->string, key) < 0) {
            first = ++it;
            count -= step + 1;
        } else count = step;
    }
    return first;
}

#if KATANA_PARSER_DEBUG

void test_lower_bound () {
    const KatanaNameToPseudoStruct *pseudoTypeMap;
    size_t count;

    pseudoTypeMap = kPseudoTypeWithArgumentsMap;
    count = sizeof(kPseudoTypeWithArgumentsMap) / sizeof(KatanaNameToPseudoStruct);

    for (size_t i = 0; i < count; i++) {
        const KatanaNameToPseudoStruct *res = lower_bound(pseudoTypeMap, count, pseudoTypeMap[i].string);
        assert(pseudoTypeMap[i].type == res->type);
    }

    pseudoTypeMap = kPseudoTypeWithoutArgumentsMap;
    count = sizeof(kPseudoTypeWithoutArgumentsMap) / sizeof(KatanaNameToPseudoStruct);

    for (size_t i = 0; i < count; i++) {
        const KatanaNameToPseudoStruct *res = lower_bound(pseudoTypeMap, count, pseudoTypeMap[i].string);
        assert(pseudoTypeMap[i].type == res->type);
    }
}

#endif // #if KATANA_PARSER_DEBUG
