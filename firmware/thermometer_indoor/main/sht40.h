#pragma once

#include <stdint.h>
#include "esp_err.h"

esp_err_t sht40_init(int sda_gpio, int scl_gpio);
esp_err_t sht40_read_temperature_humidity(int16_t *out_temperature_tenths,
                                          int16_t *out_humidity_percent);
