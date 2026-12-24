#pragma once

#include <stddef.h>
#include "esp_err.h"

esp_err_t wifi_connect_and_wait(char *ip_out, size_t ip_len);
