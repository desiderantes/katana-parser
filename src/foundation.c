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

#include "foundation.h"
#include "parser.h"

#include <stdckdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

//#undef	assert
//#define assert(x)

struct KatanaInternalParser;

const KatanaParserString kKatanaAsteriskString = {.data = "*", .length = 1};

static constexpr size_t kDefaultStringBufferSize = 12;

static void maybe_resize_string (struct KatanaInternalParser *parser,
                                 size_t additional_chars,
                                 KatanaParserString *str) {
    if (additional_chars == 0) {
        return;
    }
    size_t new_length;
    if (ckd_add(&new_length, str->length, additional_chars)) {
        abort();
    }
    if (new_length <= str->capacity) {
        return;
    }
    size_t new_capacity = str->capacity > 0 ? str->capacity : kDefaultStringBufferSize;
    while (new_capacity < new_length) {
        if (ckd_mul(&new_capacity, new_capacity, 2)) {
            new_capacity = new_length;
            break;
        }
    }
    char *new_data = katana_parser_allocate(parser, new_capacity);
    if (str->length > 0 && str->data != nullptr) {
        memcpy(new_data, str->data, str->length);
    }
    katana_parser_deallocate(parser, str->data);
    str->data = new_data;
    str->capacity = new_capacity;
}

void katana_string_init (struct KatanaInternalParser *parser,
                         KatanaParserString *output) {
    output->data = katana_parser_allocate(parser, kDefaultStringBufferSize);
    memset(output->data, 0, kDefaultStringBufferSize);
    output->length = 0;
    output->capacity = kDefaultStringBufferSize;
}

void katana_string_append_len (struct KatanaInternalParser *parser,
                               const char *str,
                               size_t len,
                               KatanaParserString *output) {
    if (len == 0 || nullptr == str) {
        return;
    }
    maybe_resize_string(parser, len, output);
    memcpy(output->data + output->length, str, len);
    output->length += len;
}

void katana_string_append_char (struct KatanaInternalParser *parser,
                                char c,
                                KatanaParserString *output) {
    maybe_resize_string(parser, 1, output);
    output->data[output->length++] = c;
}

void katana_string_append_characters (struct KatanaInternalParser *parser,
                                      const char *str, KatanaParserString *output) {
    if (nullptr == str) {
        return;
    }
    katana_string_append_len(parser, str, strlen(str), output);
}

void katana_string_prepend_characters (struct KatanaInternalParser *parser,
                                       const char *str,
                                       KatanaParserString *output) {
    if (nullptr == str) {
        return;
    }
    size_t len = strlen(str);
    if (len == 0) {
        return;
    }
    size_t new_length;
    if (ckd_add(&new_length, output->length, len)) {
        abort();
    }
    char *new_data = katana_parser_allocate(parser, new_length);
    memcpy(new_data, str, len);
    if (output->length > 0 && output->data != nullptr) {
        memcpy(new_data + len, output->data, output->length);
    }
    katana_parser_deallocate(parser, output->data);
    output->data = new_data;
    output->length = new_length;
    output->capacity = new_length;
}

void katana_string_append_string (struct KatanaInternalParser *parser,
                                  KatanaParserString *str,
                                  KatanaParserString *output) {
    if (nullptr == str) {
        return;
    }
    katana_string_append_len(parser, str->data, str->length, output);
}

void katana_string_append_css_string (struct KatanaInternalParser *parser,
                                      const char *str,
                                      KatanaParserString *output) {
    static const char kHexDigits[] = "0123456789abcdef";
    katana_string_append_char(parser, '"', output);
    if (nullptr != str) {
        for (const unsigned char *p = (const unsigned char *) str; *p != '\0'; ++p) {
            unsigned char c = *p;
            if (c == '\\' || c == '"') {
                katana_string_append_char(parser, '\\', output);
                katana_string_append_char(parser, (char) c, output);
            } else if ((c >= 0x01 && c <= 0x1f) || c == 0x7f) {
                katana_string_append_char(parser, '\\', output);
                if (c >= 0x10) {
                    katana_string_append_char(parser, kHexDigits[(unsigned) c >> 4u], output);
                }
                katana_string_append_char(parser, kHexDigits[(unsigned) c & 0x0fu], output);
                katana_string_append_char(parser, ' ', output);
            } else {
                katana_string_append_char(parser, (char) c, output);
            }
        }
    }
    katana_string_append_char(parser, '"', output);
}

void katana_string_append_css_ident (struct KatanaInternalParser *parser,
                                     const char *str,
                                     KatanaParserString *output) {
    static const char kHexDigits[] = "0123456789abcdef";
    if (nullptr == str || str[0] == '\0')
        return;

    const unsigned char *p = (const unsigned char *) str;
    size_t len = strlen(str);
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = p[i];
        bool is_first = (i == 0);
        bool is_second_after_dash = (i == 1 && p[0] == '-');
        if ((c >= 0x01 && c <= 0x1f) || c == 0x7f ||
            (is_first && c >= '0' && c <= '9') ||
            (is_second_after_dash && c >= '0' && c <= '9')) {
            katana_string_append_char(parser, '\\', output);
            if (c >= 0x10) {
                katana_string_append_char(parser, kHexDigits[(unsigned) c >> 4u], output);
            }
            katana_string_append_char(parser, kHexDigits[(unsigned) c & 0x0fu], output);
            katana_string_append_char(parser, ' ', output);
        } else if (is_first && len == 1 && c == '-') {
            katana_string_append_characters(parser, "\\-", output);
        } else if (c >= 0x80 || c == '-' || c == '_' ||
                   (c >= '0' && c <= '9') ||
                   (c >= 'a' && c <= 'z') ||
                   (c >= 'A' && c <= 'Z')) {
            katana_string_append_char(parser, (char) c, output);
        } else {
            katana_string_append_char(parser, '\\', output);
            katana_string_append_char(parser, (char) c, output);
        }
    }
}

int katana_ascii_strcasecmp (const char *a, const char *b) {
    if (a == b) {
        return 0;
    }
    if (nullptr == a) {
        return -1;
    }
    if (nullptr == b) {
        return 1;
    }
    for (;; ++a, ++b) {
        unsigned char ca = katana_ascii_tolower((unsigned char) *a);
        unsigned char cb = katana_ascii_tolower((unsigned char) *b);
        if (ca != cb || ca == '\0') {
            return (int) ca - (int) cb;
        }
    }
}

int katana_ascii_strncasecmp (const char *a, const char *b, size_t n) {
    if (n == 0 || a == b) {
        return 0;
    }
    if (nullptr == a) {
        return -1;
    }
    if (nullptr == b) {
        return 1;
    }
    for (size_t i = 0; i < n; ++i) {
        unsigned char ca = katana_ascii_tolower((unsigned char) a[i]);
        unsigned char cb = katana_ascii_tolower((unsigned char) b[i]);
        if (ca != cb || ca == '\0') {
            return (int) ca - (int) cb;
        }
    }
    return 0;
}

bool katana_string_has_prefix (const char *str, const char *prefix) {
    if (nullptr == str || nullptr == prefix) {
        return false;
    }
    size_t pre_len = strlen(prefix);
    size_t str_len = strlen(str);
    return pre_len <= str_len && katana_ascii_strncasecmp(prefix, str, pre_len) == 0;
}

void katana_string_to_lowercase ([[maybe_unused]] struct KatanaInternalParser *parser,
                                 KatanaParserString *str) {
    if (nullptr == str || nullptr == str->data) {
        return;
    }
    char *c = str->data;
    for (size_t i = 0; i < str->length; i++) {
        *c = (char) katana_ascii_tolower((unsigned char) *c);
        c++;
    }
}


const char *katana_string_to_characters (struct KatanaInternalParser *parser, const KatanaParserString *str) {
    assert(nullptr != str);
    if (nullptr == str)
        return nullptr;

    size_t alloc_size;
    if (ckd_add(&alloc_size, str->length, 1)) {
        abort();
    }
    char *buffer = katana_parser_allocate(parser, alloc_size);
    if (str->length > 0 && str->data != nullptr) {
        memcpy(buffer, str->data, str->length);
    }
    buffer[str->length] = '\0';
    return buffer;
}

const char *katana_string_to_characters_with_prefix_char (struct KatanaInternalParser *parser,
                                                          const KatanaParserString *str, const char prefix) {
    assert(str);
    if (nullptr == str)
        return nullptr;

    size_t alloc_size;
    if (ckd_add(&alloc_size, str->length, 2)) {
        abort();
    }
    char *buffer = katana_parser_allocate(parser, alloc_size);
    if (str->length > 0 && str->data != nullptr) {
        memcpy((buffer + 1), str->data, str->length);
    }
    buffer[0] = prefix;
    buffer[str->length + 1] = '\0';
    return buffer;
}

/**
 * Array
 */
void katana_array_init (struct KatanaInternalParser *parser,
                        size_t initial_capacity, KatanaArray *array) {
    array->length = 0;
    array->capacity = initial_capacity;
    if (initial_capacity > 0) {
        size_t num_bytes;
        if (ckd_mul(&num_bytes, sizeof(void *), initial_capacity)) {
            abort();
        }
        array->data = katana_parser_allocate(parser, num_bytes);
    } else {
        array->data = nullptr;
    }
}

void katana_array_destroy (struct KatanaInternalParser *parser,
                           KatanaArray *array) {
    if (array->capacity > 0) {
        katana_parser_deallocate(parser, array->data);
    }
}

static void enlarge_array_if_full (struct KatanaInternalParser *parser,
                                   KatanaArray *array) {
    if (array->length >= array->capacity) {
        if (array->capacity) {
            size_t old_num_bytes = sizeof(void *) * array->capacity;
            size_t new_capacity;
            size_t num_bytes;
            if (ckd_mul(&new_capacity, array->capacity, (size_t) 2) ||
                ckd_mul(&num_bytes, sizeof(void *), new_capacity)) {
                abort();
            }
            array->capacity = new_capacity;
            void **temp = katana_parser_allocate(parser, num_bytes);
            memcpy(temp, array->data, old_num_bytes);
            katana_parser_deallocate(parser, array->data);
            array->data = temp;
        } else {
            // 0-capacity array; no previous array to deallocate.
            array->capacity = 2;
            array->data = katana_parser_allocate(parser, sizeof(void *) * array->capacity);
        }
    }
}

void katana_array_add (struct KatanaInternalParser *parser,
                       void *element, KatanaArray *array) {
    enlarge_array_if_full(parser, array);
    assert(array->data);
    assert(array->length < array->capacity);
    array->data[array->length++] = element;
}

void *katana_array_pop (struct KatanaInternalParser *parser,
                        KatanaArray *array) {
    (void) parser;
    if (array->length == 0) {
        return nullptr;
    }
    return array->data[--array->length];
}

static bool katana_array_index_of (const KatanaArray *array, const void *element, size_t *out_index) {
    for (size_t i = 0; i < array->length; ++i) {
        if (array->data[i] == element) {
            *out_index = i;
            return true;
        }
    }
    return false;
}

void katana_array_insert_at (struct KatanaInternalParser *parser,
                             void *element, size_t index,
                             KatanaArray *array) {
    assert(index <= array->length);
    if (index > array->length) {
        return;
    }
    enlarge_array_if_full(parser, array);
    size_t tail = array->length - index;
    ++array->length;
    if (tail > 0) {
        memmove(&array->data[index + 1], &array->data[index], sizeof(void *) * tail);
    }
    array->data[index] = element;
}

void katana_array_remove (struct KatanaInternalParser *parser,
                          void *node, KatanaArray *array) {
    size_t index = 0;
    if (!katana_array_index_of(array, node, &index)) {
        return;
    }
    katana_array_remove_at(parser, index, array);
}

void *katana_array_remove_at ([[maybe_unused]] struct KatanaInternalParser *parser,
                              size_t index, KatanaArray *array) {
    assert(index < array->length);
    if (index >= array->length) {
        return nullptr;
    }
    void *result = array->data[index];
    size_t tail = array->length - index - 1;
    if (tail > 0) {
        memmove(&array->data[index], &array->data[index + 1], sizeof(void *) * tail);
    }
    --array->length;
    return result;
}

/**
 *  An alloc / free method
 */
void *katana_parser_allocate (struct KatanaInternalParser *parser, size_t size) {
    void *ptr = katana_arena_alloc(parser->arena, size);
    if (nullptr == ptr) {
        abort();
    }
    return ptr;
}

void katana_parser_deallocate ([[maybe_unused]] struct KatanaInternalParser *parser,
                               [[maybe_unused]] void *ptr) {
}

/**
 *  Chunked bump arena
 */
static constexpr size_t kKatanaArenaDefaultChunkSize = 8192;

typedef struct KatanaArenaChunk {
    struct KatanaArenaChunk *next;
    size_t capacity;
    size_t used;
    alignas(max_align_t) unsigned char data[];
} KatanaArenaChunk;

struct KatanaArena {
    KatanaArenaChunk *head;
};

KatanaArena *katana_arena_create (void) {
    KatanaArena *arena = calloc(1, sizeof(KatanaArena));
    return arena;
}

void *katana_arena_alloc (KatanaArena *arena, size_t size) {
    if (nullptr == arena) {
        return nullptr;
    }
    constexpr size_t align = alignof(max_align_t);
    size_t padded;
    if (ckd_add(&padded, size, align - 1)) {
        return nullptr;
    }
    size_t aligned = padded & ~(align - 1);
    if (aligned == 0) {
        aligned = align;
    }

    KatanaArenaChunk *chunk = arena->head;
    size_t needed;
    if (nullptr == chunk || ckd_add(&needed, chunk->used, aligned) || needed > chunk->capacity) {
        size_t cap = aligned > kKatanaArenaDefaultChunkSize ? aligned : kKatanaArenaDefaultChunkSize;
        size_t total;
        if (ckd_add(&total, sizeof(KatanaArenaChunk), cap)) {
            return nullptr;
        }
        KatanaArenaChunk *next = calloc(1, total);
        if (nullptr == next) {
            return nullptr;
        }
        next->next = chunk;
        next->capacity = cap;
        next->used = 0;
        arena->head = next;
        chunk = next;
    }

    void *ptr = chunk->data + chunk->used;
    chunk->used += aligned;
    return ptr;
}

void katana_arena_reset (KatanaArena *arena) {
    if (nullptr == arena) {
        return;
    }
    KatanaArenaChunk *retained = nullptr;
    KatanaArenaChunk *chunk = arena->head;
    while (nullptr != chunk) {
        KatanaArenaChunk *next = chunk->next;
        if (nullptr == retained && chunk->capacity == kKatanaArenaDefaultChunkSize) {
            if (chunk->used > 0) {
                memset(chunk->data, 0, chunk->used);
            }
            chunk->next = nullptr;
            chunk->used = 0;
            retained = chunk;
        } else {
            free(chunk);
        }
        chunk = next;
    }
    arena->head = retained;
}

void katana_arena_destroy (KatanaArena *arena) {
    if (nullptr == arena) {
        return;
    }
    KatanaArenaChunk *chunk = arena->head;
    while (nullptr != chunk) {
        KatanaArenaChunk *next = chunk->next;
        free(chunk);
        chunk = next;
    }
    free(arena);
}
