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
 *
 * Pure C23 selector parse + match stress-test & benchmark harness.
 * Usage: bench_selectors [--iterations N] [selector-per-line.txt]
 */

#include "katana.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_ms (void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double) ts.tv_sec * 1000.0 + (double) ts.tv_nsec / 1e6;
}

static const char *const kBuiltinSelectors[] = {
    "div",
    "div.card",
    "#main > section.content > article.post",
    "ul.nav > li.item:nth-child(2n+1) > a[href^=\"https://\"]",
    "header + main ~ footer.site-footer",
    "button.primary:hover:not(:disabled)",
    "input[type=\"text\"][data-role~=\"search\"]",
    "a[href$=\".pdf\" i]",
    "div[data-lang|=\"en\"]",
    "span[class*=\"badge\" i]",
    ":is(h1, h2, h3, h4).heading",
    ":where(section, article) > p:first-of-type",
    "article:has(> header .badge)",
    "div:has(+ p.lead)",
    "li:nth-child(even of .item)",
    "li:nth-last-child(1 of .item)",
    "p:empty",
    ":root",
    "div#app > main > div.grid > div.card:last-child",
    "a.external[target=\"_blank\"][rel~=\"noopener\"]",
    "table tbody tr:nth-of-type(odd) td:first-child",
    "form.login input:not([type=\"hidden\"]):not(:disabled)",
    "nav.breadcrumb > ol > li + li",
    "section.hero > div.overlay > h1.title",
    "div.modal[data-open=\"true\"] > button.close",
    "ul > li:only-child > span.label",
    "article.featured ~ article.post > footer",
    "div.sidebar :is(.widget, .promo):not(.hidden)",
    "main :where(.card, .panel) > header.card-header",
    "section:has(.badge.new) > h2",
    "div.toolbar > button.icon-btn[aria-label]",
    "p.lead + p + p",
    "footer.site-footer a[href^=\"mailto:\"]",
    "div[data-state=\"active\"] > span.status",
    "ol.steps > li:nth-child(3n+1)",
    "div.tabs > button.tab.active",
    "aside.drawer ul.menu > li > a",
    "header.topbar nav a.link:hover",
    "div.alert[data-level=\"warn\" i]",
    "section#pricing div.tier:not(:last-child)",
    "figure > img[alt] + figcaption",
    "div.code-block pre > code[data-lang^=\"c\"]",
    "dl.meta > dt + dd",
    "div.chip-list > span.chip:first-child",
    "div.chip-list > span.chip:last-child",
    "div.chip-list > span.chip:only-of-type",
    "div.banner:has(> a.cta)",
    "window:active > titlebar > button.close:hover",
};

typedef struct BenchNode {
    const char *tag;
    const char *id;
    const char *classes;
    const char *href;
    const char *type;
    const char *lang;
    bool hover;
    bool active;
    struct BenchNode *parent;
    struct BenchNode *prev;
    struct BenchNode *next;
    struct BenchNode *first_child;
} BenchNode;

static const char *bn_get_tag (const void *n, [[maybe_unused]] void *ud) {
    return ((const BenchNode *) n)->tag;
}

static const char *bn_get_attr (const void *n, const char *name, [[maybe_unused]] void *ud) {
    const BenchNode *bn = n;
    if (strcmp(name, "id") == 0)
        return bn->id;
    if (strcmp(name, "class") == 0)
        return bn->classes;
    if (strcmp(name, "href") == 0)
        return bn->href;
    if (strcmp(name, "type") == 0)
        return bn->type;
    if (strcmp(name, "data-lang") == 0)
        return bn->lang;
    return nullptr;
}

static bool bn_has_pseudo (const void *n, KatanaPseudoType pt,
                           [[maybe_unused]] const char *name,
                           [[maybe_unused]] const char *arg,
                           [[maybe_unused]] void *ud) {
    const BenchNode *bn = n;
    if (pt == KatanaPseudoHover)
        return bn->hover;
    if (pt == KatanaPseudoActive)
        return bn->active;
    return false;
}

static const void *bn_get_parent (const void *n, [[maybe_unused]] void *ud) {
    return ((const BenchNode *) n)->parent;
}

static const void *bn_get_prev (const void *n, [[maybe_unused]] void *ud) {
    return ((const BenchNode *) n)->prev;
}

static const void *bn_get_next (const void *n, [[maybe_unused]] void *ud) {
    return ((const BenchNode *) n)->next;
}

static const void *bn_get_first_child (const void *n, [[maybe_unused]] void *ud) {
    return ((const BenchNode *) n)->first_child;
}

static void attach_child (BenchNode *parent, BenchNode *child) {
    child->parent = parent;
    if (nullptr == parent->first_child) {
        parent->first_child = child;
        return;
    }
    BenchNode *tail = parent->first_child;
    while (nullptr != tail->next)
        tail = tail->next;
    tail->next = child;
    child->prev = tail;
}

static void build_synthetic_dom (BenchNode *pool, size_t cap) {
    static const char *const kTags[] = { "div", "section", "article", "header", "p", "ul", "li", "a", "span", "button", "footer" };
    static const char *const kClasses[] = { "card", "item", "content", "post", "badge new", "nav", "heading", "lead", "cta", "site-footer" };

    memset(pool, 0, cap * sizeof(BenchNode));
    pool[0].tag = "div";
    pool[0].id = "app";
    pool[0].classes = "root main";
    pool[0].lang = "en-US";

    for (size_t i = 1; i < cap; ++i) {
        pool[i].tag = kTags[i % (sizeof(kTags) / sizeof(kTags[0]))];
        pool[i].classes = kClasses[i % (sizeof(kClasses) / sizeof(kClasses[0]))];
        pool[i].href = (i % 4 == 0) ? "https://example.org/doc.pdf" : nullptr;
        pool[i].type = (i % 5 == 0) ? "text" : nullptr;
        pool[i].lang = (i % 3 == 0) ? "en-US" : "fr";
        pool[i].hover = (i % 7 == 0);
        pool[i].active = (i % 6 == 0);
        size_t parent_idx = (i - 1) / 4;
        attach_child(&pool[parent_idx], &pool[i]);
    }
}

static char **load_selectors_file (const char *path, size_t *out_count) {
    FILE *fp = fopen(path, "rb");
    if (nullptr == fp) {
        fprintf(stderr, "bench_selectors: failed to open %s\n", path);
        return nullptr;
    }
    size_t cap = 1024;
    size_t len = 0;
    char **lines = malloc(cap * sizeof(char *));
    char buf[4096];
    while (nullptr != fgets(buf, (int) sizeof(buf), fp)) {
        size_t slen = strlen(buf);
        while (slen > 0 && (buf[slen - 1] == '\n' || buf[slen - 1] == '\r'))
            buf[--slen] = '\0';
        if (slen == 0)
            continue;
        if (len == cap) {
            cap *= 2;
            char **next = realloc(lines, cap * sizeof(char *));
            if (nullptr == next)
                break;
            lines = next;
        }
        char *copy = malloc(slen + 1);
        memcpy(copy, buf, slen + 1);
        lines[len++] = copy;
    }
    fclose(fp);
    *out_count = len;
    return lines;
}

int main (int argc, char **argv) {
    size_t iterations = 0;
    const char *file_path = nullptr;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--iterations") == 0 && i + 1 < argc) {
            long v = strtol(argv[++i], nullptr, 10);
            if (v > 0)
                iterations = (size_t) v;
        } else {
            file_path = argv[i];
        }
    }

    char **owned_lines = nullptr;
    const char *const *selectors = kBuiltinSelectors;
    size_t n_selectors = sizeof(kBuiltinSelectors) / sizeof(kBuiltinSelectors[0]);

    if (nullptr != file_path) {
        owned_lines = load_selectors_file(file_path, &n_selectors);
        if (nullptr == owned_lines || n_selectors == 0) {
            free(owned_lines);
            return 1;
        }
        selectors = (const char *const *) owned_lines;
        if (iterations == 0)
            iterations = 1;
    } else if (iterations == 0) {
        iterations = 200;
    }

    /* 1. Benchmark selector parsing */
    KatanaOutput **compiled = calloc(n_selectors, sizeof(KatanaOutput *));
    size_t parse_errors = 0;
    double t0 = now_ms();
    for (size_t it = 0; it < iterations; ++it) {
        for (size_t i = 0; i < n_selectors; ++i) {
            if (nullptr != compiled[i])
                katana_destroy_output(compiled[i]);
            compiled[i] = katana_parse(selectors[i], strlen(selectors[i]), KatanaParserModeSelector);
            if (it == 0 && (nullptr == compiled[i] || compiled[i]->errors.length > 0))
                parse_errors++;
        }
    }
    double parse_ms = now_ms() - t0;
    size_t total_parsed = n_selectors * iterations;

    /* 2. Key classification summary */
    size_t key_counts[4] = { 0 };
    for (size_t i = 0; i < n_selectors; ++i) {
        if (nullptr == compiled[i] || nullptr == compiled[i]->selectors)
            continue;
        for (size_t j = 0; j < compiled[i]->selectors->length; ++j) {
            KatanaSelectorKey k = katana_selector_get_key(compiled[i]->selectors->data[j]);
            key_counts[k.kind]++;
        }
    }

    /* 3. Benchmark tree querying against synthetic 128-node DOM */
    BenchNode dom[128];
    build_synthetic_dom(dom, sizeof(dom) / sizeof(dom[0]));
    const KatanaMatchCallbacks cb = {
        .get_tag = bn_get_tag,
        .get_attribute = bn_get_attr,
        .has_pseudo = bn_has_pseudo,
        .get_parent = bn_get_parent,
        .get_prev_sibling = bn_get_prev,
        .get_next_sibling = bn_get_next,
        .get_first_child = bn_get_first_child,
    };

    size_t total_matches = 0;
    double t1 = now_ms();
    for (size_t it = 0; it < iterations; ++it) {
        for (size_t i = 0; i < n_selectors; ++i) {
            if (nullptr == compiled[i] || nullptr == compiled[i]->selectors)
                continue;
            total_matches += katana_query_all(compiled[i]->selectors, &dom[0], &cb, nullptr, nullptr, nullptr);
        }
    }
    double match_ms = now_ms() - t1;

    printf("Corpus: %zu selectors x %zu iterations (%zu parse errors)\n",
           n_selectors, iterations, parse_errors);
    printf("Parse:  %zu selectors in %.2f ms (%.1f selectors/ms)\n",
           total_parsed, parse_ms, parse_ms > 0.0 ? (double) total_parsed / parse_ms : 0.0);
    printf("Keys:   id=%zu class=%zu tag=%zu universal=%zu\n",
           key_counts[KatanaSelectorKeyId], key_counts[KatanaSelectorKeyClass],
           key_counts[KatanaSelectorKeyTag], key_counts[KatanaSelectorKeyUniversal]);
    printf("Query:  %zu queries over 128-node DOM in %.2f ms (%.1f queries/ms, %zu matches)\n",
           total_parsed, match_ms, match_ms > 0.0 ? (double) total_parsed / match_ms : 0.0,
           total_matches);

    for (size_t i = 0; i < n_selectors; ++i) {
        if (nullptr != compiled[i])
            katana_destroy_output(compiled[i]);
    }
    free(compiled);
    if (nullptr != owned_lines) {
        for (size_t i = 0; i < n_selectors; ++i)
            free(owned_lines[i]);
        free(owned_lines);
    }
    return 0;
}
