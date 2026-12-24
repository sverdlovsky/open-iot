#pragma once

#include <stddef.h>
#include "esp_err.h"

esp_err_t device_http_post(const char *host, int port, const char *path,
                           const char *body, char *response,
                           size_t response_size, size_t *response_len,
                           int *status_code);
