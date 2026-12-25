#include "json_util.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool json_buffer_reserve(json_buffer_t *buffer, size_t additional) {
    if (additional > SIZE_MAX - buffer->length - 1) {
        return false;
    }
    size_t needed = buffer->length + additional + 1;
    if (needed <= buffer->capacity) {
        return true;
    }

    size_t new_capacity = buffer->capacity;
    while (new_capacity < needed) {
        if (new_capacity > SIZE_MAX / 2) {
            new_capacity = needed;
            break;
        }
        new_capacity *= 2;
    }

    char *new_data = realloc(buffer->data, new_capacity);
    if (new_data == NULL) {
        return false;
    }
    buffer->data = new_data;
    buffer->capacity = new_capacity;
    return true;
}

bool json_buffer_init(json_buffer_t *buffer) {
    if (buffer == NULL) {
        return false;
    }
    buffer->capacity = 128;
    buffer->length = 0;
    buffer->data = malloc(buffer->capacity);
    if (buffer->data == NULL) {
        buffer->capacity = 0;
        return false;
    }
    buffer->data[0] = '\0';
    return true;
}

void json_buffer_free(json_buffer_t *buffer) {
    if (buffer == NULL) {
        return;
    }
    free(buffer->data);
    buffer->data = NULL;
    buffer->length = 0;
    buffer->capacity = 0;
}

bool json_buffer_append(json_buffer_t *buffer, const char *text) {
    if (buffer == NULL || text == NULL) {
        return false;
    }
    size_t text_len = strlen(text);
    if (!json_buffer_reserve(buffer, text_len)) {
        return false;
    }
    memcpy(buffer->data + buffer->length, text, text_len);
    buffer->length += text_len;
    buffer->data[buffer->length] = '\0';
    return true;
}

bool json_buffer_appendf(json_buffer_t *buffer, const char *format, ...) {
    if (buffer == NULL || format == NULL) {
        return false;
    }

    va_list args;
    va_start(args, format);
    va_list copy;
    va_copy(copy, args);
    int needed = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if (needed < 0) {
        va_end(args);
        return false;
    }

    if (!json_buffer_reserve(buffer, (size_t)needed)) {
        va_end(args);
        return false;
    }

    vsnprintf(buffer->data + buffer->length, buffer->capacity - buffer->length,
              format, args);
    va_end(args);
    buffer->length += (size_t)needed;
    return true;
}

static bool json_buffer_append_char(json_buffer_t *buffer, char value) {
    char text[2] = {value, '\0'};
    return json_buffer_append(buffer, text);
}

bool json_buffer_append_string(json_buffer_t *buffer, const char *value) {
    if (buffer == NULL || value == NULL) {
        return false;
    }
    if (!json_buffer_append_char(buffer, '"')) {
        return false;
    }

    for (const unsigned char *cursor = (const unsigned char *)value; *cursor != '\0'; cursor++) {
        switch (*cursor) {
            case '"':
                if (!json_buffer_append(buffer, "\\\"")) {
                    return false;
                }
                break;
            case '\\':
                if (!json_buffer_append(buffer, "\\\\")) {
                    return false;
                }
                break;
            case '\b':
                if (!json_buffer_append(buffer, "\\b")) {
                    return false;
                }
                break;
            case '\f':
                if (!json_buffer_append(buffer, "\\f")) {
                    return false;
                }
                break;
            case '\n':
                if (!json_buffer_append(buffer, "\\n")) {
                    return false;
                }
                break;
            case '\r':
                if (!json_buffer_append(buffer, "\\r")) {
                    return false;
                }
                break;
            case '\t':
                if (!json_buffer_append(buffer, "\\t")) {
                    return false;
                }
                break;
            default:
                if (*cursor < 0x20) {
                    if (!json_buffer_appendf(buffer, "\\u%04x", (unsigned int)*cursor)) {
                        return false;
                    }
                } else if (!json_buffer_append_char(buffer, (char)*cursor)) {
                    return false;
                }
                break;
        }
    }

    return json_buffer_append_char(buffer, '"');
}

static const char *skip_whitespace(const char *cursor) {
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n') {
        cursor++;
    }
    return cursor;
}

static const char *skip_string(const char *cursor) {
    if (*cursor != '"') {
        return NULL;
    }
    cursor++;
    while (*cursor != '\0') {
        if (*cursor == '\\') {
            cursor++;
            if (*cursor == '\0') {
                return NULL;
            }
        } else if (*cursor == '"') {
            return cursor + 1;
        }
        cursor++;
    }
    return NULL;
}

static const char *skip_value(const char *cursor);

static const char *skip_object(const char *cursor) {
    cursor++;
    cursor = skip_whitespace(cursor);
    if (*cursor == '}') {
        return cursor + 1;
    }

    while (*cursor != '\0') {
        cursor = skip_whitespace(cursor);
        if (*cursor != '"') {
            return NULL;
        }
        cursor = skip_string(cursor);
        if (cursor == NULL) {
            return NULL;
        }
        cursor = skip_whitespace(cursor);
        if (*cursor != ':') {
            return NULL;
        }
        cursor = skip_value(cursor + 1);
        if (cursor == NULL) {
            return NULL;
        }
        cursor = skip_whitespace(cursor);
        if (*cursor == ',') {
            cursor++;
            continue;
        }
        if (*cursor == '}') {
            return cursor + 1;
        }
        return NULL;
    }
    return NULL;
}

static const char *skip_array(const char *cursor) {
    cursor++;
    cursor = skip_whitespace(cursor);
    if (*cursor == ']') {
        return cursor + 1;
    }

    while (*cursor != '\0') {
        cursor = skip_value(cursor);
        if (cursor == NULL) {
            return NULL;
        }
        cursor = skip_whitespace(cursor);
        if (*cursor == ',') {
            cursor++;
            continue;
        }
        if (*cursor == ']') {
            return cursor + 1;
        }
        return NULL;
    }
    return NULL;
}

static const char *skip_value(const char *cursor) {
    cursor = skip_whitespace(cursor);
    if (*cursor == '"') {
        return skip_string(cursor);
    }
    if (*cursor == '{') {
        return skip_object(cursor);
    }
    if (*cursor == '[') {
        return skip_array(cursor);
    }

    const char *start = cursor;
    while (*cursor != '\0' && *cursor != ',' && *cursor != '}' && *cursor != ']' &&
           *cursor != ' ' && *cursor != '\t' && *cursor != '\r' && *cursor != '\n') {
        cursor++;
    }
    return cursor > start ? cursor : NULL;
}

static bool json_key_equals(const char *quoted_key, const char *expected) {
    const char *cursor = quoted_key + 1;
    while (*cursor != '\0' && *cursor != '"') {
        if (*cursor == '\\' || *expected == '\0' || *cursor != *expected) {
            return false;
        }
        cursor++;
        expected++;
    }
    return *cursor == '"' && *expected == '\0';
}

static bool json_find_value(const char *json, const char *key,
                            const char **value_start, const char **value_end) {
    if (json == NULL || key == NULL) {
        return false;
    }

    const char *cursor = skip_whitespace(json);
    if (*cursor != '{') {
        return false;
    }
    cursor++;

    while (*cursor != '\0') {
        cursor = skip_whitespace(cursor);
        if (*cursor == '}') {
            return false;
        }
        if (*cursor != '"') {
            return false;
        }

        const char *key_start = cursor;
        const char *after_key = skip_string(cursor);
        if (after_key == NULL) {
            return false;
        }
        bool matches = json_key_equals(key_start, key);

        cursor = skip_whitespace(after_key);
        if (*cursor != ':') {
            return false;
        }
        cursor = skip_whitespace(cursor + 1);

        const char *start = cursor;
        const char *end = skip_value(cursor);
        if (end == NULL) {
            return false;
        }
        if (matches) {
            *value_start = start;
            *value_end = end;
            return true;
        }

        cursor = skip_whitespace(end);
        if (*cursor == ',') {
            cursor++;
            continue;
        }
        if (*cursor == '}') {
            return false;
        }
        return false;
    }
    return false;
}

static bool copy_value_text(const char *start, const char *end, bool quoted,
                            char *out, size_t out_size) {
    if (quoted) {
        if (end - start < 2 || start[0] != '"' || end[-1] != '"') {
            return false;
        }
        start++;
        end--;
    }
    size_t length = (size_t)(end - start);
    if (length == 0 || length >= out_size) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        if (start[i] == '\\' || start[i] == '"') {
            return false;
        }
    }
    memcpy(out, start, length);
    out[length] = '\0';
    return true;
}

static bool json_get_numeric_text(const char *json, const char *key,
                                  char *out, size_t out_size) {
    const char *start = NULL;
    const char *end = NULL;
    if (!json_find_value(json, key, &start, &end)) {
        return false;
    }
    bool quoted = (*start == '"');
    return copy_value_text(start, end, quoted, out, out_size);
}

bool json_get_int64(const char *json, const char *key, int64_t *out) {
    char text[32] = {0};
    if (out == NULL || !json_get_numeric_text(json, key, text, sizeof(text))) {
        return false;
    }
    char *end = NULL;
    long long value = strtoll(text, &end, 10);
    if (end == text || *end != '\0') {
        return false;
    }
    *out = (int64_t)value;
    return true;
}

bool json_get_uint64(const char *json, const char *key, uint64_t *out) {
    char text[32] = {0};
    if (out == NULL || !json_get_numeric_text(json, key, text, sizeof(text))) {
        return false;
    }
    if (text[0] == '-') {
        return false;
    }
    char *end = NULL;
    unsigned long long value = strtoull(text, &end, 10);
    if (end == text || *end != '\0') {
        return false;
    }
    *out = (uint64_t)value;
    return true;
}
