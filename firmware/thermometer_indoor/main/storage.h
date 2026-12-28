#pragma once

#include <stddef.h>
#include "esp_err.h"

#define STORAGE_STATE_MAX_LEN 512

esp_err_t storage_init(void);
esp_err_t storage_get_primary_node(char *out, size_t out_len);
esp_err_t storage_get_primary_node_ipv6(char *out, size_t out_len);
esp_err_t storage_get_state(char *out, size_t out_len);
