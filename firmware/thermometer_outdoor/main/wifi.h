#pragma once

#include <stddef.h>
#include "esp_err.h"

typedef struct {
    char ipv4[16];
    char ipv6[48];
} network_addresses_t;

esp_err_t wifi_connect_and_wait(const char *primary_node_ipv4,
                                const char *primary_node_ipv6,
                                network_addresses_t *addresses);
