#pragma once

#include <stddef.h>
#include <stdint.h>

void telemetry_init(void);
void telemetry_enqueue(int16_t temperature_tenths, int16_t humidity_percent,
                       int64_t cat);
size_t telemetry_count(void);
void telemetry_clear(void);
char *telemetry_build_body(void);
