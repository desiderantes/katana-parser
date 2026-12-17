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

// CSS Spec: http://www.w3.org/TR/css-syntax-3/

#pragma once

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(KATANA_BUILDING)
#    define KATANA_API [[gnu::dllexport]]
#  else
#    define KATANA_API [[gnu::dllimport]]
#  endif
#else
#  define KATANA_API [[gnu::visibility("default")]]
#endif

#define KATANA_ERROR_MESSAGE_SIZE 100

typedef enum : uint8_t {
    KatanaRuleUnknown = 0,
    KatanaRuleStyle,
    KatanaRuleImport,
    KatanaRuleMedia,
    KatanaRuleFontFace,
    KatanaRuleSupports,
    KatanaRuleKeyframes,
    KatanaRuleLayer,
    KatanaRuleNamespace,
    KatanaRulePage,
    KatanaRulePageMargin,
    KatanaRuleContainer,
    KatanaRuleScope,
    KatanaRuleProperty,
    KatanaRuleStartingStyle,
    KatanaRuleCounterStyle,
    KatanaRulePositionTry,
    KatanaRuleViewTransition,
    KatanaRuleFontPaletteValues,
    KatanaRuleFontFeatureValues,
    KatanaRuleFontFeatureBlock,
} KatanaRuleType;

typedef enum : uint8_t {
    KatanaMediaQueryRestrictorNone,
    KatanaMediaQueryRestrictorOnly,
    KatanaMediaQueryRestrictorNot,
} KatanaMediaQueryRestrictor;

typedef enum : uint8_t {
    KatanaSelectorMatchUnknown = 0,
    KatanaSelectorMatchTag, // Example: div
    KatanaSelectorMatchId, // Example: #id
    KatanaSelectorMatchClass, // example: .class
    KatanaSelectorMatchPseudoClass, // Example:  :nth-child(2)
    KatanaSelectorMatchPseudoElement, // Example: ::first-line
    KatanaSelectorMatchPagePseudoClass, // ??
    KatanaSelectorMatchAttributeExact, // Example: E[foo="bar"]
    KatanaSelectorMatchAttributeSet, // Example: E[foo]
    KatanaSelectorMatchAttributeList, // Example: E[foo~="bar"]
    KatanaSelectorMatchAttributeHyphen, // Example: E[foo|="bar"]
    KatanaSelectorMatchAttributeContain, // css3: E[foo*="bar"]
    KatanaSelectorMatchAttributeBegin, // css3: E[foo^="bar"]
    KatanaSelectorMatchAttributeEnd, // css3: E[foo$="bar"]
    KatanaSelectorMatchNesting, // css-nesting-1: &
    KatanaSelectorMatchFirstAttribute = KatanaSelectorMatchAttributeExact,
} KatanaSelectorMatch;

typedef enum : uint8_t {
    KatanaSelectorRelationSubSelector, // "No space" combinator
    KatanaSelectorRelationDescendant, // "Space" combinator
    KatanaSelectorRelationChild, // > combinator
    KatanaSelectorRelationDirectAdjacent, // + combinator
    KatanaSelectorRelationIndirectAdjacent, // ~ combinator
    KatanaSelectorRelationShadowPseudo, // Special case of shadow DOM pseudo elements / shadow pseudo element
    KatanaSelectorRelationShadowDeep, // /shadow-deep/ combinator
    KatanaSelectorRelationColumn // || column combinator
} KatanaSelectorRelation;

typedef enum : uint8_t {
    KatanaPseudoNotParsed,
    KatanaPseudoUnknown,
    KatanaPseudoEmpty,
    KatanaPseudoFirstChild,
    KatanaPseudoFirstOfType,
    KatanaPseudoLastChild,
    KatanaPseudoLastOfType,
    KatanaPseudoOnlyChild,
    KatanaPseudoOnlyOfType,
    KatanaPseudoFirstLine,
    KatanaPseudoFirstLetter,
    KatanaPseudoNthChild,
    KatanaPseudoNthOfType,
    KatanaPseudoNthLastChild,
    KatanaPseudoNthLastOfType,
    KatanaPseudoLink,
    KatanaPseudoVisited,
    KatanaPseudoAny,
    KatanaPseudoIs,
    KatanaPseudoWhere,
    KatanaPseudoAnyLink,
    KatanaPseudoAutofill,
    KatanaPseudoHover,
    KatanaPseudoDrag,
    KatanaPseudoFocus,
    KatanaPseudoActive,
    KatanaPseudoChecked,
    KatanaPseudoEnabled,
    KatanaPseudoFullPageMedia,
    KatanaPseudoDefault,
    KatanaPseudoDisabled,
    KatanaPseudoOptional,
    KatanaPseudoRequired,
    KatanaPseudoReadOnly,
    KatanaPseudoReadWrite,
    KatanaPseudoValid,
    KatanaPseudoInvalid,
    KatanaPseudoIndeterminate,
    KatanaPseudoTarget,
    KatanaPseudoBefore,
    KatanaPseudoAfter,
    KatanaPseudoBackdrop,
    KatanaPseudoLang,
    KatanaPseudoNot, // :not(selector), selector is Kind of KatanaSelector
    KatanaPseudoResizer,
    KatanaPseudoRoot,
    KatanaPseudoScope,
    KatanaPseudoScrollbar,
    KatanaPseudoScrollbarButton,
    KatanaPseudoScrollbarCorner,
    KatanaPseudoScrollbarThumb,
    KatanaPseudoScrollbarTrack,
    KatanaPseudoScrollbarTrackPiece,
    KatanaPseudoWindowInactive,
    KatanaPseudoCornerPresent,
    KatanaPseudoDecrement,
    KatanaPseudoIncrement,
    KatanaPseudoHorizontal,
    KatanaPseudoVertical,
    KatanaPseudoStart,
    KatanaPseudoEnd,
    KatanaPseudoDoubleButton,
    KatanaPseudoSingleButton,
    KatanaPseudoNoButton,
    KatanaPseudoSelection,
    KatanaPseudoLeftPage,
    KatanaPseudoRightPage,
    KatanaPseudoFirstPage,
    KatanaPseudoFullScreen,
    KatanaPseudoFullScreenDocument,
    KatanaPseudoFullScreenAncestor,
    KatanaPseudoInRange,
    KatanaPseudoOutOfRange,
    KatanaPseudoWebKitCustomElement,
    KatanaPseudoCue,
    KatanaPseudoFutureCue,
    KatanaPseudoPastCue,
    KatanaPseudoUnresolved,
    KatanaPseudoContent,
    KatanaPseudoHost,
    KatanaPseudoHostContext,
    KatanaPseudoShadow,
    KatanaPseudoSpatialNavigationFocus,
    KatanaPseudoListBox,
    KatanaPseudoHas,
    KatanaPseudoFocusVisible,
    KatanaPseudoFocusWithin,
    KatanaPseudoPlaceholderShown,
    KatanaPseudoUserValid,
    KatanaPseudoUserInvalid,
    KatanaPseudoModal,
    KatanaPseudoPopoverOpen,
    KatanaPseudoDefined,
    KatanaPseudoBlank,
    KatanaPseudoLocalLink,
    KatanaPseudoTargetWithin,
    KatanaPseudoCurrent,
    KatanaPseudoPlaying,
    KatanaPseudoPaused,
    KatanaPseudoMuted,
    KatanaPseudoBuffering,
    KatanaPseudoStalled,
    KatanaPseudoOpen,
    KatanaPseudoClosed,
    KatanaPseudoDir,
    KatanaPseudoState,
    KatanaPseudoPlaceholder,
    KatanaPseudoMarker,
    KatanaPseudoFileSelectorButton,
    KatanaPseudoTargetText,
    KatanaPseudoPart,
    KatanaPseudoSlotted,
    KatanaPseudoHighlight,
    KatanaPseudoViewTransition,
    KatanaPseudoViewTransitionGroup,
    KatanaPseudoViewTransitionImagePair,
    KatanaPseudoViewTransitionOld,
    KatanaPseudoViewTransitionNew
} KatanaPseudoType;

typedef enum : uint8_t {
    KatanaAttributeMatchTypeCaseSensitive,
    KatanaAttributeMatchTypeCaseInsensitive,
    KatanaAttributeMatchTypeCaseSensitiveExplicit,
} KatanaAttributeMatchType;

typedef enum : uint8_t {
    KATANA_VALUE_UNKNOWN = 0,
    KATANA_VALUE_NUMBER,
    KATANA_VALUE_PERCENTAGE,
    KATANA_VALUE_EMS,
    KATANA_VALUE_EXS,
    KATANA_VALUE_REMS,
    KATANA_VALUE_CHS,
    KATANA_VALUE_PX,
    KATANA_VALUE_CM,
    KATANA_VALUE_MM,
    KATANA_VALUE_IN,
    KATANA_VALUE_PT,
    KATANA_VALUE_PC,
    KATANA_VALUE_DEG,
    KATANA_VALUE_RAD,
    KATANA_VALUE_GRAD,
    KATANA_VALUE_TURN,
    KATANA_VALUE_MS,
    KATANA_VALUE_S,
    KATANA_VALUE_HZ,
    KATANA_VALUE_KHZ,
    KATANA_VALUE_DIMENSION,
    KATANA_VALUE_STRING,
    KATANA_VALUE_URI,
    KATANA_VALUE_IDENT,
    KATANA_VALUE_ATTR,
    KATANA_VALUE_COUNTER,
    KATANA_VALUE_RECT,
    KATANA_VALUE_RGBCOLOR,
    KATANA_VALUE_VW,
    KATANA_VALUE_VH,
    KATANA_VALUE_VMIN,
    KATANA_VALUE_VMAX,
    KATANA_VALUE_DPPX,
    KATANA_VALUE_DPI,
    KATANA_VALUE_DPCM,
    KATANA_VALUE_FR,
    KATANA_VALUE_UNICODE_RANGE,
    KATANA_VALUE_PARSER_OPERATOR,
    KATANA_VALUE_PARSER_INTEGER,
    KATANA_VALUE_PARSER_HEXCOLOR,
    KATANA_VALUE_PARSER_FUNCTION,
    KATANA_VALUE_PARSER_LIST,
    KATANA_VALUE_PARSER_IDENTIFIER,
    KATANA_VALUE_COUNTER_NAME,
    KATANA_VALUE_SHAPE,
    KATANA_VALUE_QUAD,
    KATANA_VALUE_CALC,
    KATANA_VALUE_CALC_PERCENTAGE_WITH_NUMBER,
    KATANA_VALUE_CALC_PERCENTAGE_WITH_LENGTH,
    KATANA_VALUE_VARIABLE_NAME,
    KATANA_VALUE_PROPERTY_ID,
    KATANA_VALUE_VALUE_ID,
    KATANA_VALUE_SVW,
    KATANA_VALUE_SVH,
    KATANA_VALUE_SVI,
    KATANA_VALUE_SVB,
    KATANA_VALUE_SVMIN,
    KATANA_VALUE_SVMAX,
    KATANA_VALUE_LVW,
    KATANA_VALUE_LVH,
    KATANA_VALUE_LVI,
    KATANA_VALUE_LVB,
    KATANA_VALUE_LVMIN,
    KATANA_VALUE_LVMAX,
    KATANA_VALUE_DVW,
    KATANA_VALUE_DVH,
    KATANA_VALUE_DVI,
    KATANA_VALUE_DVB,
    KATANA_VALUE_DVMIN,
    KATANA_VALUE_DVMAX,
    KATANA_VALUE_VI,
    KATANA_VALUE_VB,
    KATANA_VALUE_CQW,
    KATANA_VALUE_CQH,
    KATANA_VALUE_CQI,
    KATANA_VALUE_CQB,
    KATANA_VALUE_CQMIN,
    KATANA_VALUE_CQMAX,
    KATANA_VALUE_LH,
    KATANA_VALUE_RLH,
    KATANA_VALUE_CAP,
    KATANA_VALUE_RCAP,
    KATANA_VALUE_IC,
    KATANA_VALUE_RIC,
    KATANA_VALUE_REX,
    KATANA_VALUE_RCH,
    KATANA_VALUE_Q,
    KATANA_VALUE_PARSER_BRACKET_LIST,
    KATANA_VALUE_PARSER_BRACE_BLOCK,
} KatanaValueUnit;

typedef enum : uint8_t {
    KatanaValueInvalid = 0,
    KatanaValueInherit,
    KatanaValueInitial,
    KatanaValueNone,
    KatanaValueCustom,
} KatanaValueID;

typedef enum : uint8_t { KatanaParseError } KatanaErrorType;

typedef struct {
    const char *local; // tag local name
    const char *prefix; // namesapce identifier
    const char *uri; // namesapce uri
} KatanaQualifiedName;

typedef struct {
    /** Data elements. Pointers to nodes owned by the output arena and freed
     * together by `katana_destroy_output`.
     */
    void **data;

    /** Number of elements currently in the array. */
    size_t length;

    /** Current array capacity. */
    size_t capacity;
} KatanaArray;

typedef struct {
    const char *encoding;
    KatanaArray /* KatanaRule */ rules;
    KatanaArray /* KatanaImportRule */ imports;
    KatanaArray /* KatanaNamespaceRule */ namespaces;
} KatanaStylesheet;

typedef struct {
    const char *name;
    KatanaRuleType type;
} KatanaRule;

typedef struct {
    KatanaRule base;
    KatanaArray * /* KatanaSelector */ selectors;
    KatanaArray * /* KatanaDeclaration */ declarations;
    KatanaArray * /* KatanaRule */ rules;
} KatanaStyleRule;

typedef struct {
    const char *text;
    int first_line;
    int first_column;
    int last_line;
    int last_column;
} KatanaComment;

/**
 * The `@font-face` at-rule.
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaFontFaceRule;

/**
 * The `@namespace` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *prefix;
    const char *uri;
} KatanaNamespaceRule;

/**
 * The `@import` at-rule.
 */
typedef struct {
    KatanaRule base;
    /**
     * The part following `@import `
     */
    const char *href;
    /**
     * Optional cascade layer name (`""` for anonymous `layer`, NULL if omitted)
     */
    const char *layer;
    /**
     * Optional `@import ... supports(...)` condition string (NULL if omitted)
     */
    const char *supports;
    /**
     * The media list belonging to this import rule
     */
    KatanaArray * /* KatanaMediaQuery* */ medias;
} KatanaImportRule;

/**
 * The `@keyframes` at-rule.
 * Spec: http://www.w3.org/TR/css3-animations/#keyframes
 */
typedef struct {
    KatanaRule base;
    /**
     * The vendor prefix in `@keyframes`, or `undefined` if there is none.
     */
    const char *name;
    KatanaArray * /* KatanaKeyframe */ keyframes;
} KatanaKeyframesRule;

typedef struct {
    KatanaArray * /* KatanaValue: `percentage`, `from`, `to` */ selectors;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaKeyframe;

/**
 * The `@media` at-rule.
 */
typedef struct {
    KatanaRule base;
    /**
     * The part following `@media `
     */
    KatanaArray *medias;
    /**
     * An `Array` of nodes with the types `rule`, `comment` and any of the
     at-rule types.
     */
    KatanaArray * /* KatanaRule */ rules;
    KatanaArray * /* KatanaDeclaration */ declarations; /* non-NULL only when nested directly with decls */
} KatanaMediaRule;

/**
 * The `@supports` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *condition;
    KatanaArray * /* KatanaRule */ rules;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaSupportsRule;

/**
 * The `@layer` at-rule.
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* const char * */ names;
    KatanaArray * /* KatanaRule */ rules; /* NULL for statement form `@layer a, b;` */
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaLayerRule;

/**
 * The `@container` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *name;
    const char *condition;
    KatanaArray * /* KatanaRule */ rules;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaContainerRule;

/**
 * The `@scope` at-rule.
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* KatanaSelector */ root;
    KatanaArray * /* KatanaSelector */ limit;
    KatanaArray * /* KatanaRule */ rules;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaScopeRule;

/**
 * The `@property` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *name;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaPropertyRule;

/**
 * The `@starting-style` at-rule.
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* KatanaRule */ rules;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaStartingStyleRule;

/**
 * A `@top-center` / margin box rule inside `@page`.
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaPageMarginRule;

/**
 * The `@page` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *selector;
    KatanaArray * /* KatanaDeclaration */ declarations;
    KatanaArray * /* KatanaPageMarginRule */ margin_rules;
} KatanaPageRule;

/**
 * The `@counter-style` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *name;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaCounterStyleRule;

/**
 * The `@position-try` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *name;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaPositionTryRule;

/**
 * The `@view-transition` at-rule.
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaViewTransitionRule;

/**
 * The `@font-palette-values` at-rule.
 */
typedef struct {
    KatanaRule base;
    const char *name;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaFontPaletteValuesRule;

/**
 * A feature block inside `@font-feature-values` (e.g. `@stylistic { ... }`).
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* KatanaDeclaration */ declarations;
} KatanaFontFeatureBlockRule;

/**
 * The `@font-feature-values` at-rule.
 */
typedef struct {
    KatanaRule base;
    KatanaArray * /* const char * */ families;
    KatanaArray * /* KatanaFontFeatureBlockRule */ rules;
} KatanaFontFeatureValuesRule;

/**
 * Media Query Exp List
 * Spec: http://www.w3.org/TR/mediaqueries-4/
 */

typedef struct {
    KatanaMediaQueryRestrictor restrictor;
    const char *type;
    KatanaArray *expressions;
    bool ignored;
} KatanaMediaQuery;

typedef struct {
    const char *feature;
    KatanaArray *values;
    const char *raw;
    bool is_range;
    bool is_or;
} KatanaMediaQueryExp;

typedef struct {
    const char *value;

    union {
        struct {
            int a; // Used for :nth-*
            int b; // Used for :nth-*
        } nth;

        KatanaAttributeMatchType attributeMatchType; // used for attribute selector (with value)
    } bits;

    KatanaQualifiedName *attribute;
    const char *argument; // Used for :contains, :lang, :nth-*
    KatanaArray *selectors; // Used for :any and :not
} KatanaSelectorRareData;

typedef struct KatanaSelector {
    unsigned specificity;
    KatanaSelectorMatch match;
    KatanaPseudoType pseudo;
    KatanaSelectorRelation relation;
    KatanaQualifiedName *tag;
    KatanaSelectorRareData *data;
    struct KatanaSelector *tagHistory;
} KatanaSelector;

[[nodiscard]] KATANA_API
unsigned katana_calc_specificity_for_selector (const KatanaSelector *selector);

/**
 * DOM-agnostic callbacks for `katana_match_selector()` and
 * `katana_match_selector_list()`. All callbacks are optional (NULL means
 * "not supported / does not match"); `user_data` is forwarded unchanged.
 */
typedef struct {
    /** Return the element's tag/local name (e.g. "div", "window"), or NULL. */
    const char *(*get_tag) (const void *node, void *user_data);

    /** Return true if `node` has the given `id` (exact match). If NULL,
     *  falls back to `get_attribute(node, "id", user_data)`. */
    bool (*has_id) (const void *node, const char *id, void *user_data);

    /** Return true if `node` has the given CSS class name. If NULL, falls back
     *  to whitespace-separated token lookup in `get_attribute(node, "class", user_data)`. */
    bool (*has_class) (const void *node, const char *cls, void *user_data);

    /** Return the value of attribute `name` on `node` (may be "" for empty
     *  attributes), or NULL if the attribute is absent. */
    const char *(*get_attribute) (const void *node, const char *name, void *user_data);

    /** Return true if `node` matches a dynamic/state pseudo-class not handled
     *  structurally (e.g. `:hover`, `:active`, `:disabled`, `:focus`, `:lang`,
     *  or custom pseudo-classes). `name` has no leading ':'. */
    bool (*has_pseudo) (const void *node, KatanaPseudoType pseudo, const char *name,
                        const char *argument, void *user_data);

    /** Return the parent element of `node`, or NULL if `node` is the root. */
    const void *(*get_parent) (const void *node, void *user_data);

    /** Return the previous element sibling of `node`, or NULL if first. */
    const void *(*get_prev_sibling) (const void *node, void *user_data);

    /** Return the next element sibling of `node`, or NULL if last. */
    const void *(*get_next_sibling) (const void *node, void *user_data);

    /** Return the first child element of `node` (used for `:empty` and `:has()`),
     *  or NULL if `node` has no element children. */
    const void *(*get_first_child) (const void *node, void *user_data);

    /** Return true if `node` is empty (no element children and no non-empty
     *  text nodes). If NULL, `:empty` falls back to `get_first_child(node) == NULL`. */
    bool (*is_empty) (const void *node, void *user_data);

    /** Optional callback for CSS Nesting 1 `&` (`KatanaSelectorMatchNesting`).
     *  Return true if the enclosing parent selector matches `node`, and
     *  optionally write the parent's matching specificity to `*out_specificity`. */
    bool (*match_nesting) (const void *node, unsigned *out_specificity, void *user_data);

    /** Set true for case-sensitive tag matching (e.g. XML/SVG); default false
     *  uses ASCII case-insensitive tag matching (HTML / UI widgets). */
    bool case_sensitive_tags;
} KatanaMatchCallbacks;

/**
 * Match a single compiled `KatanaSelector` against `node` using `callbacks`.
 * If `out_specificity` is non-NULL and the selector matches, writes the
 * effective specificity (including any specificity contributed by `&` nesting).
 */
[[nodiscard]] KATANA_API
bool katana_match_selector (const KatanaSelector *selector, const void *node,
                            const KatanaMatchCallbacks *callbacks, void *user_data,
                            unsigned *out_specificity);

/**
 * Match a selector list (`KatanaArray` of `KatanaSelector*`, e.g. from
 * `KatanaStyleRule.selectors` or `KatanaOutput.selectors`) against `node`.
 * Returns true if any selector matches; if `out_specificity` is non-NULL,
 * writes the highest specificity among all matching selectors.
 */
[[nodiscard]] KATANA_API
bool katana_match_selector_list (const KatanaArray *selectors, const void *node,
                                 const KatanaMatchCallbacks *callbacks, void *user_data,
                                 unsigned *out_specificity);

/**
 * Visitor callback for `katana_query_all()`. Return true to continue traversal,
 * or false to stop early.
 */
typedef bool (*KatanaQueryVisitor) (const void *node, unsigned specificity, void *visitor_data);

/**
 * Traverse the subtree rooted at `root` (inclusive) in document order and return
 * the first node matching `selectors`, or NULL if none matches.
 */
[[nodiscard]] KATANA_API
const void *katana_query_first (const KatanaArray *selectors, const void *root,
                                const KatanaMatchCallbacks *callbacks, void *user_data,
                                unsigned *out_specificity);

/**
 * Traverse the subtree rooted at `root` (inclusive) in document order, invoking
 * `visitor` (if non-NULL) for every node matching `selectors`. Stops early if
 * `visitor` returns false. Returns the number of matching nodes visited.
 */
KATANA_API
size_t katana_query_all (const KatanaArray *selectors, const void *root,
                         const KatanaMatchCallbacks *callbacks, void *user_data,
                         KatanaQueryVisitor visitor, void *visitor_data);

/**
 * Walk upward from `node` (inclusive) via `callbacks->get_parent` and return
 * the nearest ancestor matching `selectors` (DOM `Element.closest()`), or NULL.
 */
[[nodiscard]] KATANA_API
const void *katana_closest (const KatanaArray *selectors, const void *node,
                            const KatanaMatchCallbacks *callbacks, void *user_data,
                            unsigned *out_specificity);

/**
 * Classification of the most selective required key in a selector's rightmost
 * compound, for O(1) rule bucketing (ID > CLASS > TAG > UNIVERSAL).
 */
typedef enum : uint8_t {
    KatanaSelectorKeyUniversal = 0,
    KatanaSelectorKeyTag,
    KatanaSelectorKeyClass,
    KatanaSelectorKeyId,
} KatanaSelectorKeyKind;

typedef struct {
    KatanaSelectorKeyKind kind;
    /** Borrowed from the selector's `KatanaOutput` arena, or NULL for UNIVERSAL. */
    const char *value;
} KatanaSelectorKey;

/**
 * Extract the most selective required key from the rightmost compound of
 * `selector` (e.g. `#app` > `.btn` > `div` > universal).
 */
[[nodiscard]] KATANA_API
KatanaSelectorKey katana_selector_get_key (const KatanaSelector *selector);

typedef struct {
    // property name
    const char *property;

    // property value
    KatanaArray * /* KatanaValue */ values;

    // is this property marked important
    bool important;

    // origin css text of the property
    const char *raw;
} KatanaDeclaration;

typedef struct {
    const char *name;
    KatanaArray *args;
} KatanaValueFunction;

typedef struct KatanaValue {
    KatanaValueID id;
    bool isInt;

    union {
        /** Used only when `unit == KATANA_VALUE_PARSER_OPERATOR`. */
        int iValue;
        /** Used for all numeric and dimension values, including when `isInt` is true. */
        double fValue;
        const char *string;
        KatanaValueFunction *function;
        KatanaArray *list;
    };

    KatanaValueUnit unit;
    const char *raw;
} KatanaValue;

typedef struct {
    KatanaErrorType type;
    int first_line;
    int first_column;
    int last_line;
    int last_column;
    char message[KATANA_ERROR_MESSAGE_SIZE];
} KatanaError;

/**
 * Parser mode
 */
typedef enum KatanaParserMode : uint8_t {
    // Normal CSS content used in External CSS files or Internal CSS, may include more than 1 css rules.
    KatanaParserModeStylesheet,

    // Single CSS rule like "@import", "selector{...}"
    KatanaParserModeRule,

    KatanaParserModeKeyframeRule,
    KatanaParserModeKeyframeKeyList,
    KatanaParserModeMediaList,

    // CSS property value like "1px", "1em", "#eee"
    KatanaParserModeValue,

    // CSS selector like ".pages.active"
    KatanaParserModeSelector,

    // Inline stylesheet like "width: 20px; height: 20px;"
    KatanaParserModeDeclarationList,

    // Single CSS declaration like "color: red !important"
    KatanaParserModeDeclaration,
} KatanaParserMode;

typedef struct KatanaInternalOutput {
    // Complete CSS string
    KatanaStylesheet *stylesheet;

    union {
        // fragmental CSS string
        KatanaRule *rule;
        KatanaKeyframe *keyframe;
        KatanaArray *keyframe_keys;
        KatanaArray *values;
        KatanaArray *medias;
        KatanaArray * /* KatanaDeclaration */ declarations;
        KatanaDeclaration *declaration;
        KatanaArray *selectors;
    };

    KatanaParserMode mode;
    KatanaArray /* KatanaError */ errors;
    KatanaArray /* KatanaComment */ comments;
} KatanaOutput;

/**
 *  Parse a complete or fragmental CSS string
 *
 *  @param str  Input CSS string
 *  @param len  Length of the input CSS string
 *  @param mode Parser mode, depends on the input
 *
 *  @return The result of parsing
 */
[[nodiscard]] KATANA_API
KatanaOutput *katana_parse (const char *str, size_t len, KatanaParserMode mode);

/**
 *  Convenience wrapper for NUL-terminated CSS strings.
 */
[[nodiscard]] KATANA_API
KatanaOutput *katana_parse_string (const char *str, KatanaParserMode mode);

/**
 *  Parse a complete CSS file
 *
 *  @param fp `FILE` point to the CSS file
 *
 *  @return The result of parsing
 */
[[nodiscard]] KATANA_API
KatanaOutput *katana_parse_in(FILE * fp);

/**
 *  Free the output
 *
 *  @param output The result of parsing
 */
KATANA_API
void katana_destroy_output (KatanaOutput *output);

/**
 *  Print the formatted CSS string to stdout
 *
 *  @param output The result of parsing
 *
 *  @return The origin output
 */
KATANA_API
KatanaOutput *katana_dump_output (KatanaOutput *output);

/**
 *  Print the formatted CSS string to an arbitrary FILE stream
 */
KATANA_API
void katana_dump_output_to_file (const KatanaOutput *output, FILE *stream);
