#pragma once

#include <stdint.h>
#include "esp_err.h"

esp_err_t ds18b20_init(int gpio_num);
esp_err_t ds18b20_read_temperature_tenths(int16_t *out_tenths);
