#include "telemetry.h"

#include <stdio.h>

#include "json_util.h"
#include "sdkconfig.h"

typedef struct {
    int16_t temperature_tenths;
    int16_t humidity_percent;
    int64_t cat;
} telemetry_packet_t;

#define QUEUE_MAX_ITEMS CONFIG_TEL_QUEUE_MAX

static telemetry_packet_t s_queue[QUEUE_MAX_ITEMS];
static size_t s_head;
static size_t s_count;

void telemetry_init(void) {
    s_head = 0;
    s_count = 0;
}

void telemetry_enqueue(int16_t temperature_tenths, int16_t humidity_percent,
                       int64_t cat) {
    if (s_count >= QUEUE_MAX_ITEMS) {
        s_head = (s_head + 1) % QUEUE_MAX_ITEMS;
        s_count--;
    }

    size_t index = (s_head + s_count) % QUEUE_MAX_ITEMS;
    s_queue[index].temperature_tenths = temperature_tenths;
    s_queue[index].humidity_percent = humidity_percent;
    s_queue[index].cat = cat;
    s_count++;
}

size_t telemetry_count(void) {
    return s_count;
}

void telemetry_clear(void) {
    s_head = 0;
    s_count = 0;
}

static void format_temperature_tenths(int16_t tenths, char *out, size_t out_size) {
    int value = (int)tenths;
    const char *sign = "";
    if (value < 0) {
        sign = "-";
        value = -value;
    }
    snprintf(out, out_size, "%s%d.%d", sign, value / 10, value % 10);
}

char *telemetry_build_body(void) {
    json_buffer_t buffer = {0};
    if (!json_buffer_init(&buffer)) {
        return NULL;
    }

    bool ok = json_buffer_appendf(&buffer, "{\"device_id\":%d,\"packets\":[",
                                  CONFIG_DEVICE_ID);

    for (size_t i = 0; ok && i < s_count; i++) {
        const telemetry_packet_t *packet = &s_queue[(s_head + i) % QUEUE_MAX_ITEMS];
        char temperature[16] = {0};
        format_temperature_tenths(packet->temperature_tenths, temperature,
                                  sizeof(temperature));
        ok = json_buffer_appendf(
            &buffer,
            "%s{\"payload\":{\"t\":%s,\"h\":%d},\"cat\":%lld}",
            i > 0 ? "," : "", temperature, (int)packet->humidity_percent,
            (long long)packet->cat);
    }

    if (ok) {
        ok = json_buffer_append(&buffer, "]}");
    }
    if (!ok) {
        json_buffer_free(&buffer);
        return NULL;
    }
    return buffer.data;
}
