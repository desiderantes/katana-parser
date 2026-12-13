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

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "katana.h"

/* Minimal JSON reader sufficient for SimonSapin/css-parsing-tests vectors. */

typedef struct {
    const char *s;
    size_t pos;
    size_t len;
} Json;

static void skip_ws (Json *j) {
    while (j->pos < j->len && isspace((unsigned char) j->s[j->pos])) {
        j->pos++;
    }
}

static bool hex4 (const char *p, uint32_t *out) {
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) {
        unsigned char c = (unsigned char) p[i];
        v <<= 4u;
        if (c >= '0' && c <= '9') v |= (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (uint32_t)(c - 'A' + 10);
        else return false;
    }
    *out = v;
    return true;
}

static bool append_utf8 (char **buf, size_t *len, size_t *cap, uint32_t cp) {
    if (*len + 5 > *cap) {
        size_t new_cap = (*cap == 0) ? 64 : (*cap * 2);
        char *grown = realloc(*buf, new_cap);
        if (!grown) {
            return false;
        }
        *buf = grown;
        *cap = new_cap;
    }
    if (cp <= 0x7Fu) {
        (*buf)[(*len)++] = (char) cp;
    } else if (cp <= 0x7FFu) {
        (*buf)[(*len)++] = (char) (0xC0u | (cp >> 6u));
        (*buf)[(*len)++] = (char) (0x80u | (cp & 0x3Fu));
    } else if (cp <= 0xFFFFu) {
        (*buf)[(*len)++] = (char) (0xE0u | (cp >> 12u));
        (*buf)[(*len)++] = (char) (0x80u | ((cp >> 6u) & 0x3Fu));
        (*buf)[(*len)++] = (char) (0x80u | (cp & 0x3Fu));
    } else {
        (*buf)[(*len)++] = (char) (0xF0u | (cp >> 18u));
        (*buf)[(*len)++] = (char) (0x80u | ((cp >> 12u) & 0x3Fu));
        (*buf)[(*len)++] = (char) (0x80u | ((cp >> 6u) & 0x3Fu));
        (*buf)[(*len)++] = (char) (0x80u | (cp & 0x3Fu));
    }
    return true;
}

static char *parse_json_string (Json *j, size_t *out_len) {
    skip_ws(j);
    if (j->pos >= j->len || j->s[j->pos] != '"') return nullptr;
    j->pos++;

    size_t len = 0, cap = 64;
    char *buf = malloc(cap);
    if (!buf) return nullptr;

    while (j->pos < j->len && j->s[j->pos] != '"') {
        unsigned char c = (unsigned char) j->s[j->pos++];
        if (c == '\\' && j->pos < j->len) {
            char esc = j->s[j->pos++];
            bool ok = true;
            switch (esc) {
                case '"':
                case '\\':
                case '/': ok = append_utf8(&buf, &len, &cap, (unsigned char) esc);
                    break;
                case 'b': ok = append_utf8(&buf, &len, &cap, '\b');
                    break;
                case 'f': ok = append_utf8(&buf, &len, &cap, '\f');
                    break;
                case 'n': ok = append_utf8(&buf, &len, &cap, '\n');
                    break;
                case 'r': ok = append_utf8(&buf, &len, &cap, '\r');
                    break;
                case 't': ok = append_utf8(&buf, &len, &cap, '\t');
                    break;
                case 'u': {
                    uint32_t cp = 0;
                    if (j->pos + 4 <= j->len && hex4(j->s + j->pos, &cp)) {
                        j->pos += 4;
                        if (cp >= 0xD800u && cp <= 0xDBFFu &&
                            j->pos + 6 <= j->len && j->s[j->pos] == '\\' && j->s[j->pos + 1] == 'u') {
                            uint32_t low = 0;
                            if (hex4(j->s + j->pos + 2, &low) && low >= 0xDC00u && low <= 0xDFFFu) {
                                j->pos += 6;
                                cp = 0x10000u + (((cp - 0xD800u) << 10u) | (low - 0xDC00u));
                            }
                        }
                        ok = append_utf8(&buf, &len, &cap, cp);
                    }
                    break;
                }
                default: ok = append_utf8(&buf, &len, &cap, (unsigned char) esc);
                    break;
            }
            if (!ok) {
                free(buf);
                return nullptr;
            }
        } else {
            if (len + 2 > cap) {
                size_t new_cap = cap * 2;
                char *grown = realloc(buf, new_cap);
                if (!grown) {
                    free(buf);
                    return nullptr;
                }
                buf = grown;
                cap = new_cap;
            }
            buf[len++] = (char) c;
        }
    }
    if (j->pos < j->len && j->s[j->pos] == '"') j->pos++;
    buf[len] = '\0';
    if (out_len) *out_len = len;
    return buf;
}

static bool skip_json_value (Json *j) {
    skip_ws(j);
    if (j->pos >= j->len) return false;
    char c = j->s[j->pos];
    if (c == '"') {
        char *s = parse_json_string(j, nullptr);
        free(s);
        return s != nullptr;
    }
    if (c == '[' || c == '{') {
        char close = (c == '[') ? ']' : '}';
        j->pos++;
        skip_ws(j);
        if (j->pos < j->len && j->s[j->pos] == close) {
            j->pos++;
            return true;
        }
        while (j->pos < j->len) {
            if (c == '{') {
                char *k = parse_json_string(j, nullptr);
                free(k);
                if (!k) return false;
                skip_ws(j);
                if (j->pos >= j->len || j->s[j->pos] != ':') return false;
                j->pos++;
            }
            if (!skip_json_value(j)) return false;
            skip_ws(j);
            if (j->pos < j->len && j->s[j->pos] == ',') {
                j->pos++;
                continue;
            }
            if (j->pos < j->len && j->s[j->pos] == close) {
                j->pos++;
                return true;
            }
            return false;
        }
        return false;
    }
    while (j->pos < j->len && !isspace((unsigned char) j->s[j->pos]) &&
           j->s[j->pos] != ',' && j->s[j->pos] != ']' && j->s[j->pos] != '}') {
        j->pos++;
    }
    return true;
}

/* Parse an expected value and return the expected number of valid rules/declarations. */
static int parse_expected_count (Json *j) {
    skip_ws(j);
    if (j->pos >= j->len || j->s[j->pos] != '[') {
        skip_json_value(j);
        return 1;
    }
    j->pos++; /* '[' */
    skip_ws(j);
    if (j->pos < j->len && j->s[j->pos] == ']') {
        j->pos++;
        return 0;
    }
    if (j->s[j->pos] == '"') {
        /* Single item like ["error", ...] or ["qualified rule", ...] */
        char *tag = parse_json_string(j, nullptr);
        int count = (tag && strcmp(tag, "error") == 0) ? 0 : 1;
        free(tag);
        skip_ws(j);
        while (j->pos < j->len && j->s[j->pos] == ',') {
            j->pos++;
            skip_json_value(j);
            skip_ws(j);
        }
        if (j->pos < j->len && j->s[j->pos] == ']') j->pos++;
        return count;
    }
    /* Array of items: count non-error elements */
    int count = 0;
    while (j->pos < j->len) {
        count += parse_expected_count(j);
        skip_ws(j);
        if (j->pos < j->len && j->s[j->pos] == ',') {
            j->pos++;
            continue;
        }
        if (j->pos < j->len && j->s[j->pos] == ']') {
            j->pos++;
            break;
        }
        break;
    }
    return count;
}

static size_t actual_count (const KatanaOutput *out, KatanaParserMode mode) {
    switch (mode) {
        case KatanaParserModeStylesheet:
            return out->stylesheet ? (out->stylesheet->rules.length + out->stylesheet->imports.length) : 0u;
        case KatanaParserModeRule:
            return out->rule ? 1u : 0u;
        case KatanaParserModeDeclarationList:
            return (out->declarations ? out->declarations->length : 0u) +
                   (out->stylesheet ? (out->stylesheet->rules.length + out->stylesheet->imports.length) : 0u);
        case KatanaParserModeDeclaration:
            return out->declaration ? 1u : 0u;
        default:
            return 0u;
    }
}

static char *read_file (const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return nullptr;
    size_t cap = 4096;
    size_t len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        fclose(f);
        return nullptr;
    }
    for (;;) {
        size_t avail = cap - 1 - len;
        size_t chunk = fread(buf + len, 1, avail, f);
        len += chunk;
        if (chunk < avail) {
            if (ferror(f)) {
                free(buf);
                fclose(f);
                return nullptr;
            }
            break;
        }
        if (cap > (size_t) (64 * 1024 * 1024)) {
            free(buf);
            fclose(f);
            return nullptr;
        }
        size_t new_cap = cap * 2;
        char *grown = realloc(buf, new_cap);
        if (!grown) {
            free(buf);
            fclose(f);
            return nullptr;
        }
        buf = grown;
        cap = new_cap;
    }
    buf[len] = '\0';
    fclose(f);
    *out_len = len;
    return buf;
}

typedef struct {
    const char *file;
    KatanaParserMode mode;
} Suite;

static const Suite kSuites[] = {
    {"stylesheet.json", KatanaParserModeStylesheet},
    {"rule_list.json", KatanaParserModeStylesheet},
    {"one_rule.json", KatanaParserModeRule},
    {"declaration_list.json", KatanaParserModeDeclarationList},
    {"one_declaration.json", KatanaParserModeDeclaration},
};

int main (int argc, char **argv) {
    const char *tests_dir = nullptr;
    const char *summary_path = nullptr;
    bool strict = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tests-dir") == 0 && i + 1 < argc) {
            tests_dir = argv[++i];
        } else if (strcmp(argv[i], "--summary") == 0 && i + 1 < argc) {
            summary_path = argv[++i];
        } else if (strcmp(argv[i], "--strict") == 0) {
            strict = true;
        }
    }
    if (!tests_dir) {
        fprintf(stderr, "Usage: %s --tests-dir <dir> [--summary <file>] [--strict]\n", argv[0]);
        return 2;
    }

    FILE *summary = summary_path ? fopen(summary_path, "a") : nullptr;
    const char *hdr =
            "### css-parsing-tests Scorecard\n\n"
            "| Suite | Matched | Total | Pass % |\n"
            "|---|---:|---:|---:|\n";
    fputs(hdr, stdout);
    if (summary) fputs(hdr, summary);

    int total_matched = 0, total_cases = 0;

    for (size_t si = 0; si < sizeof(kSuites) / sizeof(kSuites[0]); si++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", tests_dir, kSuites[si].file);
        size_t len = 0;
        char *content = read_file(path, &len);
        if (!content) continue;

        Json j = {content, 0, len};
        skip_ws(&j);
        if (j.pos >= j.len || j.s[j.pos] != '[') {
            free(content);
            continue;
        }
        j.pos++;

        int matched = 0, cases = 0;
        while (j.pos < j.len) {
            skip_ws(&j);
            if (j.pos >= j.len || j.s[j.pos] == ']') break;

            size_t css_len = 0;
            char *css = parse_json_string(&j, &css_len);
            if (!css) break;

            skip_ws(&j);
            if (j.pos < j.len && j.s[j.pos] == ',') j.pos++;

            int exp = parse_expected_count(&j);
            KatanaOutput *out = katana_parse(css, css_len, kSuites[si].mode);
            free(css);
            if (!out) {
                fprintf(stderr, "ERROR: katana_parse returned NULL on %s[%d]\n", kSuites[si].file, cases);
                free(content);
                if (summary) fclose(summary);
                return 1;
            }
            if (exp >= 0 && actual_count(out, kSuites[si].mode) == (size_t) exp) {
                matched++;
            }
            katana_destroy_output(out);
            cases++;

            skip_ws(&j);
            if (j.pos < j.len && j.s[j.pos] == ',') j.pos++;
        }
        free(content);

        total_matched += matched;
        total_cases += cases;
        double pct = cases ? (100.0 * matched / cases) : 0.0;
        printf("| `%s` | %d | %d | %.1f%% |\n", kSuites[si].file, matched, cases, pct);
        if (summary) {
            fprintf(summary, "| `%s` | %d | %d | %.1f%% |\n", kSuites[si].file, matched, cases, pct);
        }
    }

    double total_pct = total_cases ? (100.0 * total_matched / total_cases) : 0.0;
    printf("| **Total** | **%d** | **%d** | **%.1f%%** |\n", total_matched, total_cases, total_pct);
    if (summary) {
        fprintf(summary, "| **Total** | **%d** | **%d** | **%.1f%%** |\n", total_matched, total_cases, total_pct);
        fclose(summary);
    }

    return (strict && total_matched != total_cases) ? 1 : 0;
}
