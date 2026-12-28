#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} json_buffer_t;

bool json_buffer_init(json_buffer_t *buffer);
void json_buffer_free(json_buffer_t *buffer);
bool json_buffer_append(json_buffer_t *buffer, const char *text);
bool json_buffer_appendf(json_buffer_t *buffer, const char *format, ...);
bool json_buffer_append_string(json_buffer_t *buffer, const char *value);

bool json_get_int64(const char *json, const char *key, int64_t *out);
bool json_get_uint64(const char *json, const char *key, uint64_t *out);
