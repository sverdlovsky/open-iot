#include "telemetry.h"

#include <stdio.h>

#include "cJSON.h"
#include "sdkconfig.h"

typedef struct {
    uint64_t id;
    int16_t temperature_tenths;
    int64_t cat;
} telemetry_packet_t;

#define QUEUE_MAX_ITEMS CONFIG_TELEMETRY_QUEUE_MAX_ITEMS

static telemetry_packet_t s_queue[QUEUE_MAX_ITEMS];
static size_t s_head;
static size_t s_count;

void telemetry_init(void) {
    s_head = 0;
    s_count = 0;
}

void telemetry_enqueue(uint64_t id, int16_t temperature_tenths, int64_t cat) {
    if (s_count >= QUEUE_MAX_ITEMS) {
        s_head = (s_head + 1) % QUEUE_MAX_ITEMS;
        s_count--;
    }

    size_t index = (s_head + s_count) % QUEUE_MAX_ITEMS;
    s_queue[index].id = id;
    s_queue[index].temperature_tenths = temperature_tenths;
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

char *telemetry_build_body(void) {
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return NULL;
    }

    cJSON_AddNumberToObject(root, "device_id", CONFIG_DEVICE_ID);

    cJSON *packets = cJSON_CreateArray();
    if (packets == NULL) {
        cJSON_Delete(root);
        return NULL;
    }
    cJSON_AddItemToObject(root, "packets", packets);

    for (size_t i = 0; i < s_count; i++) {
        const telemetry_packet_t *packet =
            &s_queue[(s_head + i) % QUEUE_MAX_ITEMS];

        cJSON *item = cJSON_CreateObject();
        if (item == NULL) {
            cJSON_Delete(root);
            return NULL;
        }

        char id_string[24];
        snprintf(id_string, sizeof(id_string), "%llu",
                 (unsigned long long)packet->id);
        cJSON_AddStringToObject(item, "id", id_string);

        cJSON *payload = cJSON_CreateObject();
        if (payload == NULL) {
            cJSON_Delete(item);
            cJSON_Delete(root);
            return NULL;
        }
        cJSON_AddNumberToObject(payload, "temperature",
                                (double)packet->temperature_tenths / 10.0);
        cJSON_AddItemToObject(item, "payload", payload);

        cJSON_AddNumberToObject(item, "cat", (double)packet->cat);
        cJSON_AddItemToArray(packets, item);
    }

    char *body = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return body;
}
