/**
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

#include "katana.h"
#include "foundation.h"

#include <string.h>

#define KATANA_MATCH_MAX_DEPTH 64
#define KATANA_QUERY_MAX_DEPTH 512

static bool is_css_whitespace (char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

static bool ascii_eq (const char *a, const char *b, bool case_insensitive) {
    if (nullptr == a || nullptr == b)
        return false;
    return case_insensitive ? (katana_ascii_strcasecmp(a, b) == 0) : (strcmp(a, b) == 0);
}

static bool ascii_eqn (const char *a, const char *b, size_t n, bool case_insensitive) {
    if (!case_insensitive)
        return memcmp(a, b, n) == 0;
    for (size_t i = 0; i < n; ++i) {
        if (katana_ascii_tolower((unsigned char) a[i]) !=
            katana_ascii_tolower((unsigned char) b[i]))
            return false;
    }
    return true;
}

static bool token_list_contains (const char *list, const char *needle, bool case_insensitive) {
    if (nullptr == list || nullptr == needle || *needle == '\0')
        return false;
    size_t nlen = strlen(needle);
    const char *p = list;
    while (*p != '\0') {
        while (*p != '\0' && is_css_whitespace(*p))
            ++p;
        const char *start = p;
        while (*p != '\0' && !is_css_whitespace(*p))
            ++p;
        size_t tok_len = (size_t) (p - start);
        if (tok_len == nlen && ascii_eqn(start, needle, nlen, case_insensitive))
            return true;
    }
    return false;
}

static bool match_attribute (const KatanaSelector *s, const void *node,
                             const KatanaMatchCallbacks *cb, void *user_data) {
    if (nullptr == cb->get_attribute || nullptr == s->data ||
        nullptr == s->data->attribute || nullptr == s->data->attribute->local)
        return false;

    const char *attr_val = cb->get_attribute(node, s->data->attribute->local, user_data);
    if (nullptr == attr_val)
        return false;

    if (s->match == KatanaSelectorMatchAttributeSet)
        return true;

    const char *target = s->data->value;
    if (nullptr == target)
        return false;

    bool ci = s->data->bits.attributeMatchType == KatanaAttributeMatchTypeCaseInsensitive;
    size_t tlen = strlen(target);
    size_t vlen = strlen(attr_val);

    switch (s->match) {
        case KatanaSelectorMatchAttributeExact:
            return ascii_eq(attr_val, target, ci);

        case KatanaSelectorMatchAttributeList:
            return token_list_contains(attr_val, target, ci);

        case KatanaSelectorMatchAttributeHyphen:
            if (vlen == tlen)
                return ascii_eqn(attr_val, target, tlen, ci);
            return vlen > tlen && attr_val[tlen] == '-' &&
                   ascii_eqn(attr_val, target, tlen, ci);

        case KatanaSelectorMatchAttributeBegin:
            return tlen > 0 && vlen >= tlen && ascii_eqn(attr_val, target, tlen, ci);

        case KatanaSelectorMatchAttributeEnd:
            return tlen > 0 && vlen >= tlen &&
                   ascii_eqn(attr_val + (vlen - tlen), target, tlen, ci);

        case KatanaSelectorMatchAttributeContain:
            if (tlen == 0 || vlen < tlen)
                return false;
            for (size_t i = 0; i <= vlen - tlen; ++i) {
                if (ascii_eqn(attr_val + i, target, tlen, ci))
                    return true;
            }
            return false;

        default:
            return false;
    }
}

static bool nth_matches (int idx, int a, int b) {
    if (idx < 1)
        return false;
    if (a == 0)
        return idx == b;
    int diff = idx - b;
    if (a > 0)
        return diff >= 0 && (diff % a) == 0;
    return diff <= 0 && (diff % a) == 0;
}

static bool same_tag (const void *a, const void *b,
                      const KatanaMatchCallbacks *cb, void *user_data) {
    if (nullptr == cb->get_tag)
        return false;
    const char *ta = cb->get_tag(a, user_data);
    const char *tb = cb->get_tag(b, user_data);
    return ascii_eq(ta, tb, !cb->case_sensitive_tags);
}

static bool match_selector_internal (const KatanaSelector *sel, const void *node,
                                     const KatanaMatchCallbacks *cb, void *user_data,
                                     const void *has_scope, unsigned *out_extra_sp,
                                     int depth);

static bool match_selector_list_internal (const KatanaArray *selectors, const void *node,
                                          const KatanaMatchCallbacks *cb, void *user_data,
                                          unsigned *out_extra_sp, int depth) {
    if (nullptr == selectors)
        return false;
    bool matched = false;
    unsigned best_extra = 0;
    for (size_t i = 0; i < selectors->length; ++i) {
        const KatanaSelector *sub = selectors->data[i];
        if (nullptr == sub)
            continue;
        unsigned sub_extra = 0;
        if (match_selector_internal(sub, node, cb, user_data, nullptr, &sub_extra, depth + 1)) {
            if (!matched || sub_extra > best_extra) {
                matched = true;
                best_extra = sub_extra;
            }
        }
    }
    if (matched && nullptr != out_extra_sp)
        *out_extra_sp += best_extra;
    return matched;
}

static KatanaSelectorRelation selector_tail_relation (const KatanaSelector *sel) {
    const KatanaSelector *end = sel;
    while (nullptr != end->tagHistory)
        end = end->tagHistory;
    return end->relation;
}

static bool search_subtree_for_has (const KatanaSelector *rel_sel, const void *root,
                                    const void *scope, const KatanaMatchCallbacks *cb,
                                    void *user_data, int depth) {
    if (nullptr == root || depth > KATANA_MATCH_MAX_DEPTH)
        return false;
    if (match_selector_internal(rel_sel, root, cb, user_data, scope, nullptr, depth + 1))
        return true;
    if (nullptr == cb->get_first_child)
        return false;
    for (const void *child = cb->get_first_child(root, user_data);
         nullptr != child;
         child = (nullptr != cb->get_next_sibling) ? cb->get_next_sibling(child, user_data) : nullptr) {
        if (search_subtree_for_has(rel_sel, child, scope, cb, user_data, depth + 1))
            return true;
    }
    return false;
}

static bool match_has_pseudo (const KatanaArray *rel_selectors, const void *node,
                              const KatanaMatchCallbacks *cb, void *user_data, int depth) {
    if (nullptr == rel_selectors || depth > KATANA_MATCH_MAX_DEPTH)
        return false;

    for (size_t i = 0; i < rel_selectors->length; ++i) {
        const KatanaSelector *rel = rel_selectors->data[i];
        if (nullptr == rel)
            continue;
        KatanaSelectorRelation tail_rel = selector_tail_relation(rel);
        if (tail_rel == KatanaSelectorRelationDirectAdjacent ||
            tail_rel == KatanaSelectorRelationIndirectAdjacent) {
            if (nullptr == cb->get_next_sibling)
                continue;
            for (const void *sib = cb->get_next_sibling(node, user_data);
                 nullptr != sib;
                 sib = cb->get_next_sibling(sib, user_data)) {
                if (search_subtree_for_has(rel, sib, node, cb, user_data, depth + 1))
                    return true;
                if (tail_rel == KatanaSelectorRelationDirectAdjacent && nullptr == rel->tagHistory)
                    break;
            }
        } else {
            if (nullptr == cb->get_first_child)
                continue;
            for (const void *child = cb->get_first_child(node, user_data);
                 nullptr != child;
                 child = (nullptr != cb->get_next_sibling) ? cb->get_next_sibling(child, user_data) : nullptr) {
                if (search_subtree_for_has(rel, child, node, cb, user_data, depth + 1))
                    return true;
            }
        }
    }
    return false;
}

static bool match_nth_pseudo (const KatanaSelector *s, const void *node,
                              const KatanaMatchCallbacks *cb, void *user_data, int depth) {
    if (nullptr == s->data)
        return false;
    bool from_end = (s->pseudo == KatanaPseudoNthLastChild ||
                     s->pseudo == KatanaPseudoNthLastOfType);
    bool by_type = (s->pseudo == KatanaPseudoNthOfType ||
                    s->pseudo == KatanaPseudoNthLastOfType);
    const KatanaArray *filter = !by_type ? s->data->selectors : nullptr;

    if (nullptr != filter &&
        !match_selector_list_internal(filter, node, cb, user_data, nullptr, depth + 1))
        return false;

    const void *(*step) (const void *, void *) =
        from_end ? cb->get_next_sibling : cb->get_prev_sibling;
    if (nullptr == step)
        return false;

    int idx = 1;
    for (const void *sib = step(node, user_data); nullptr != sib; sib = step(sib, user_data)) {
        if (by_type && !same_tag(sib, node, cb, user_data))
            continue;
        if (nullptr != filter &&
            !match_selector_list_internal(filter, sib, cb, user_data, nullptr, depth + 1))
            continue;
        ++idx;
    }

    return nth_matches(idx, s->data->bits.nth.a, s->data->bits.nth.b);
}

static bool match_pseudo_class (const KatanaSelector *s, const void *node,
                                const KatanaMatchCallbacks *cb, void *user_data,
                                unsigned *out_extra_sp, int depth) {
    switch (s->pseudo) {
        case KatanaPseudoIs:
        case KatanaPseudoWhere:
        case KatanaPseudoAny:
            if (nullptr == s->data || nullptr == s->data->selectors)
                return false;
            return match_selector_list_internal(
                s->data->selectors, node, cb, user_data,
                (s->pseudo == KatanaPseudoWhere) ? nullptr : out_extra_sp, depth);

        case KatanaPseudoNot:
            if (nullptr == s->data || nullptr == s->data->selectors)
                return false;
            return !match_selector_list_internal(
                s->data->selectors, node, cb, user_data, nullptr, depth);

        case KatanaPseudoHas:
            if (nullptr == s->data || nullptr == s->data->selectors)
                return false;
            return match_has_pseudo(s->data->selectors, node, cb, user_data, depth);

        case KatanaPseudoRoot:
            if (nullptr != cb->get_parent)
                return cb->get_parent(node, user_data) == nullptr;
            if (nullptr != cb->has_pseudo)
                return cb->has_pseudo(node, s->pseudo, "root", nullptr, user_data);
            return false;

        case KatanaPseudoEmpty:
            if (nullptr != cb->is_empty)
                return cb->is_empty(node, user_data);
            if (nullptr != cb->get_first_child)
                return cb->get_first_child(node, user_data) == nullptr;
            if (nullptr != cb->has_pseudo)
                return cb->has_pseudo(node, s->pseudo, "empty", nullptr, user_data);
            return false;

        case KatanaPseudoFirstChild:
            return nullptr != cb->get_prev_sibling &&
                   cb->get_prev_sibling(node, user_data) == nullptr;

        case KatanaPseudoLastChild:
            return nullptr != cb->get_next_sibling &&
                   cb->get_next_sibling(node, user_data) == nullptr;

        case KatanaPseudoOnlyChild:
            return nullptr != cb->get_prev_sibling && nullptr != cb->get_next_sibling &&
                   cb->get_prev_sibling(node, user_data) == nullptr &&
                   cb->get_next_sibling(node, user_data) == nullptr;

        case KatanaPseudoFirstOfType:
            if (nullptr == cb->get_prev_sibling)
                return false;
            for (const void *sib = cb->get_prev_sibling(node, user_data);
                 nullptr != sib;
                 sib = cb->get_prev_sibling(sib, user_data)) {
                if (same_tag(sib, node, cb, user_data))
                    return false;
            }
            return true;

        case KatanaPseudoLastOfType:
            if (nullptr == cb->get_next_sibling)
                return false;
            for (const void *sib = cb->get_next_sibling(node, user_data);
                 nullptr != sib;
                 sib = cb->get_next_sibling(sib, user_data)) {
                if (same_tag(sib, node, cb, user_data))
                    return false;
            }
            return true;

        case KatanaPseudoOnlyOfType:
            if (nullptr == cb->get_prev_sibling || nullptr == cb->get_next_sibling)
                return false;
            for (const void *sib = cb->get_prev_sibling(node, user_data);
                 nullptr != sib;
                 sib = cb->get_prev_sibling(sib, user_data)) {
                if (same_tag(sib, node, cb, user_data))
                    return false;
            }
            for (const void *sib = cb->get_next_sibling(node, user_data);
                 nullptr != sib;
                 sib = cb->get_next_sibling(sib, user_data)) {
                if (same_tag(sib, node, cb, user_data))
                    return false;
            }
            return true;

        case KatanaPseudoNthChild:
        case KatanaPseudoNthLastChild:
        case KatanaPseudoNthOfType:
        case KatanaPseudoNthLastOfType:
            if (nullptr == s->data)
                return false;
            return match_nth_pseudo(s, node, cb, user_data, depth);

        default:
            if (nullptr == cb->has_pseudo)
                return false;
            return cb->has_pseudo(
                node, s->pseudo,
                (nullptr != s->data) ? s->data->value : nullptr,
                (nullptr != s->data) ? s->data->argument : nullptr,
                user_data);
    }
}

static bool match_simple (const KatanaSelector *s, const void *node,
                          const KatanaMatchCallbacks *cb, void *user_data,
                          unsigned *out_extra_sp, int depth) {
    switch (s->match) {
        case KatanaSelectorMatchTag: {
            if (nullptr == s->tag || nullptr == s->tag->local)
                return false;
            if (strcmp(s->tag->local, "*") == 0)
                return true;
            if (nullptr == cb->get_tag)
                return false;
            return ascii_eq(cb->get_tag(node, user_data), s->tag->local,
                            !cb->case_sensitive_tags);
        }

        case KatanaSelectorMatchId: {
            if (nullptr == s->data || nullptr == s->data->value)
                return false;
            if (nullptr != cb->has_id)
                return cb->has_id(node, s->data->value, user_data);
            if (nullptr != cb->get_attribute) {
                const char *id = cb->get_attribute(node, "id", user_data);
                return nullptr != id && strcmp(id, s->data->value) == 0;
            }
            return false;
        }

        case KatanaSelectorMatchClass: {
            if (nullptr == s->data || nullptr == s->data->value)
                return false;
            if (nullptr != cb->has_class)
                return cb->has_class(node, s->data->value, user_data);
            if (nullptr != cb->get_attribute) {
                const char *cls = cb->get_attribute(node, "class", user_data);
                return token_list_contains(cls, s->data->value, false);
            }
            return false;
        }

        case KatanaSelectorMatchAttributeSet:
        case KatanaSelectorMatchAttributeExact:
        case KatanaSelectorMatchAttributeList:
        case KatanaSelectorMatchAttributeHyphen:
        case KatanaSelectorMatchAttributeBegin:
        case KatanaSelectorMatchAttributeEnd:
        case KatanaSelectorMatchAttributeContain:
            return match_attribute(s, node, cb, user_data);

        case KatanaSelectorMatchPseudoClass:
            return match_pseudo_class(s, node, cb, user_data, out_extra_sp, depth);

        case KatanaSelectorMatchNesting: {
            if (nullptr == cb->match_nesting)
                return false;
            unsigned parent_sp = 0;
            if (!cb->match_nesting(node, &parent_sp, user_data))
                return false;
            if (nullptr != out_extra_sp)
                *out_extra_sp += parent_sp;
            return true;
        }

        default:
            return false;
    }
}

static bool match_has_anchor (const KatanaSelector *tail, const void *cur,
                              const void *has_scope, const KatanaMatchCallbacks *cb,
                              void *user_data) {
    switch (tail->relation) {
        case KatanaSelectorRelationChild:
            return nullptr != cb->get_parent && cb->get_parent(cur, user_data) == has_scope;

        case KatanaSelectorRelationDirectAdjacent:
            return nullptr != cb->get_prev_sibling &&
                   cb->get_prev_sibling(cur, user_data) == has_scope;

        case KatanaSelectorRelationIndirectAdjacent:
            if (nullptr == cb->get_prev_sibling)
                return false;
            for (const void *sib = cb->get_prev_sibling(cur, user_data);
                 nullptr != sib;
                 sib = cb->get_prev_sibling(sib, user_data)) {
                if (sib == has_scope)
                    return true;
            }
            return false;

        case KatanaSelectorRelationSubSelector:
        case KatanaSelectorRelationDescendant:
        default:
            if (nullptr == cb->get_parent)
                return false;
            for (const void *anc = cb->get_parent(cur, user_data);
                 nullptr != anc;
                 anc = cb->get_parent(anc, user_data)) {
                if (anc == has_scope)
                    return true;
            }
            return false;
    }
}

static bool match_selector_internal (const KatanaSelector *sel, const void *node,
                                     const KatanaMatchCallbacks *cb, void *user_data,
                                     const void *has_scope, unsigned *out_extra_sp,
                                     int depth) {
    if (nullptr == sel || nullptr == node || depth > KATANA_MATCH_MAX_DEPTH)
        return false;

    unsigned extra = 0;
    const KatanaSelector *s = sel;
    while (nullptr != s) {
        if (!match_simple(s, node, cb, user_data, &extra, depth))
            return false;

        if (nullptr == s->tagHistory) {
            if (nullptr != has_scope &&
                !match_has_anchor(s, node, has_scope, cb, user_data))
                return false;
            if (nullptr != out_extra_sp)
                *out_extra_sp += extra;
            return true;
        }

        switch (s->relation) {
            case KatanaSelectorRelationSubSelector:
                s = s->tagHistory;
                continue;

            case KatanaSelectorRelationChild: {
                if (nullptr == cb->get_parent)
                    return false;
                const void *parent = cb->get_parent(node, user_data);
                if (nullptr == parent)
                    return false;
                unsigned tail_extra = 0;
                if (!match_selector_internal(s->tagHistory, parent, cb, user_data,
                                             has_scope, &tail_extra, depth + 1))
                    return false;
                if (nullptr != out_extra_sp)
                    *out_extra_sp += extra + tail_extra;
                return true;
            }

            case KatanaSelectorRelationDescendant: {
                if (nullptr == cb->get_parent)
                    return false;
                for (const void *anc = cb->get_parent(node, user_data);
                     nullptr != anc;
                     anc = cb->get_parent(anc, user_data)) {
                    unsigned tail_extra = 0;
                    if (match_selector_internal(s->tagHistory, anc, cb, user_data,
                                                has_scope, &tail_extra, depth + 1)) {
                        if (nullptr != out_extra_sp)
                            *out_extra_sp += extra + tail_extra;
                        return true;
                    }
                    if (anc == has_scope)
                        break;
                }
                return false;
            }

            case KatanaSelectorRelationDirectAdjacent: {
                if (nullptr == cb->get_prev_sibling)
                    return false;
                const void *prev = cb->get_prev_sibling(node, user_data);
                if (nullptr == prev)
                    return false;
                unsigned tail_extra = 0;
                if (!match_selector_internal(s->tagHistory, prev, cb, user_data,
                                             has_scope, &tail_extra, depth + 1))
                    return false;
                if (nullptr != out_extra_sp)
                    *out_extra_sp += extra + tail_extra;
                return true;
            }

            case KatanaSelectorRelationIndirectAdjacent: {
                if (nullptr == cb->get_prev_sibling)
                    return false;
                for (const void *prev = cb->get_prev_sibling(node, user_data);
                     nullptr != prev;
                     prev = cb->get_prev_sibling(prev, user_data)) {
                    unsigned tail_extra = 0;
                    if (match_selector_internal(s->tagHistory, prev, cb, user_data,
                                                has_scope, &tail_extra, depth + 1)) {
                        if (nullptr != out_extra_sp)
                            *out_extra_sp += extra + tail_extra;
                        return true;
                    }
                    if (prev == has_scope)
                        break;
                }
                return false;
            }

            default:
                return false;
        }
    }

    if (nullptr != out_extra_sp)
        *out_extra_sp += extra;
    return true;
}

bool katana_match_selector (const KatanaSelector *selector, const void *node,
                            const KatanaMatchCallbacks *callbacks, void *user_data,
                            unsigned *out_specificity) {
    if (nullptr == selector || nullptr == node || nullptr == callbacks)
        return false;

    unsigned extra_sp = 0;
    if (!match_selector_internal(selector, node, callbacks, user_data, nullptr, &extra_sp, 0))
        return false;

    if (nullptr != out_specificity) {
        unsigned base_sp = (selector->specificity != 0)
                               ? selector->specificity
                               : katana_calc_specificity_for_selector(selector);
        *out_specificity = base_sp + extra_sp;
    }
    return true;
}

bool katana_match_selector_list (const KatanaArray *selectors, const void *node,
                                 const KatanaMatchCallbacks *callbacks, void *user_data,
                                 unsigned *out_specificity) {
    if (nullptr == selectors || nullptr == node || nullptr == callbacks)
        return false;

    bool matched = false;
    unsigned best_sp = 0;
    for (size_t i = 0; i < selectors->length; ++i) {
        const KatanaSelector *sel = selectors->data[i];
        if (nullptr == sel)
            continue;
        unsigned sp = 0;
        if (katana_match_selector(sel, node, callbacks, user_data, &sp)) {
            if (!matched || sp > best_sp) {
                matched = true;
                best_sp = sp;
            }
        }
    }

    if (matched && nullptr != out_specificity)
        *out_specificity = best_sp;
    return matched;
}

static const void *query_first_walk (const KatanaArray *selectors, const void *node,
                                     const KatanaMatchCallbacks *cb, void *user_data,
                                     unsigned *out_specificity, int depth) {
    if (nullptr == node || depth > KATANA_QUERY_MAX_DEPTH)
        return nullptr;

    if (katana_match_selector_list(selectors, node, cb, user_data, out_specificity))
        return node;

    if (nullptr == cb->get_first_child)
        return nullptr;

    for (const void *child = cb->get_first_child(node, user_data);
         nullptr != child;
         child = (nullptr != cb->get_next_sibling) ? cb->get_next_sibling(child, user_data) : nullptr) {
        const void *found = query_first_walk(selectors, child, cb, user_data,
                                             out_specificity, depth + 1);
        if (nullptr != found)
            return found;
    }
    return nullptr;
}

const void *katana_query_first (const KatanaArray *selectors, const void *root,
                                const KatanaMatchCallbacks *callbacks, void *user_data,
                                unsigned *out_specificity) {
    if (nullptr == selectors || nullptr == root || nullptr == callbacks)
        return nullptr;
    return query_first_walk(selectors, root, callbacks, user_data, out_specificity, 0);
}

static bool query_all_walk (const KatanaArray *selectors, const void *node,
                            const KatanaMatchCallbacks *cb, void *user_data,
                            KatanaQueryVisitor visitor, void *visitor_data,
                            size_t *count, int depth) {
    if (nullptr == node || depth > KATANA_QUERY_MAX_DEPTH)
        return true;

    unsigned sp = 0;
    if (katana_match_selector_list(selectors, node, cb, user_data, &sp)) {
        (*count)++;
        if (nullptr != visitor && !visitor(node, sp, visitor_data))
            return false;
    }

    if (nullptr == cb->get_first_child)
        return true;

    for (const void *child = cb->get_first_child(node, user_data);
         nullptr != child;
         child = (nullptr != cb->get_next_sibling) ? cb->get_next_sibling(child, user_data) : nullptr) {
        if (!query_all_walk(selectors, child, cb, user_data, visitor, visitor_data,
                            count, depth + 1))
            return false;
    }
    return true;
}

size_t katana_query_all (const KatanaArray *selectors, const void *root,
                         const KatanaMatchCallbacks *callbacks, void *user_data,
                         KatanaQueryVisitor visitor, void *visitor_data) {
    if (nullptr == selectors || nullptr == root || nullptr == callbacks)
        return 0;
    size_t count = 0;
    query_all_walk(selectors, root, callbacks, user_data, visitor, visitor_data, &count, 0);
    return count;
}

const void *katana_closest (const KatanaArray *selectors, const void *node,
                            const KatanaMatchCallbacks *callbacks, void *user_data,
                            unsigned *out_specificity) {
    if (nullptr == selectors || nullptr == node || nullptr == callbacks)
        return nullptr;
    int depth = 0;
    for (const void *cur = node; nullptr != cur && depth <= KATANA_QUERY_MAX_DEPTH; ++depth) {
        if (katana_match_selector_list(selectors, cur, callbacks, user_data, out_specificity))
            return cur;
        cur = (nullptr != callbacks->get_parent) ? callbacks->get_parent(cur, user_data) : nullptr;
    }
    return nullptr;
}

KatanaSelectorKey katana_selector_get_key (const KatanaSelector *selector) {
    KatanaSelectorKey key = { .kind = KatanaSelectorKeyUniversal, .value = nullptr };
    const KatanaSelector *s = selector;
    while (nullptr != s) {
        if (s->match == KatanaSelectorMatchId && nullptr != s->data && nullptr != s->data->value) {
            key.kind = KatanaSelectorKeyId;
            key.value = s->data->value;
            return key;
        }
        if (s->match == KatanaSelectorMatchClass && nullptr != s->data && nullptr != s->data->value &&
            key.kind < KatanaSelectorKeyClass) {
            key.kind = KatanaSelectorKeyClass;
            key.value = s->data->value;
        } else if (s->match == KatanaSelectorMatchTag && nullptr != s->tag &&
                   nullptr != s->tag->local && strcmp(s->tag->local, "*") != 0 &&
                   key.kind < KatanaSelectorKeyTag) {
            key.kind = KatanaSelectorKeyTag;
            key.value = s->tag->local;
        }

        if (s->relation != KatanaSelectorRelationSubSelector)
            break;
        s = s->tagHistory;
    }
    return key;
}
