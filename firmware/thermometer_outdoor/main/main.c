#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "app_config.h"
#include "cJSON.h"
#include "device_http.h"
#include "direct_api.h"
#include "ds18b20.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "health_server.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "storage.h"
#include "telemetry.h"
#include "wifi.h"

static const char *TAG = "thermometer_outdoor";

static void set_device_time(int64_t unix_seconds) {
    struct timeval tv = {
        .tv_sec = (time_t)unix_seconds,
        .tv_usec = 0,
    };
    if (settimeofday(&tv, NULL) != 0) {
        ESP_LOGW(TAG, "Failed to set device time");
    }
}

static char *build_hello_body(const char *ip) {
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return NULL;
    }

    cJSON_AddNumberToObject(root, "id", CONFIG_DEVICE_ID);
    cJSON_AddStringToObject(root, "ip", ip);
    cJSON_AddStringToObject(root, "name", CONFIG_DEVICE_NAME);
    cJSON_AddStringToObject(root, "kind", CONFIG_DEVICE_KIND);
    if (CONFIG_DEVICE_ROOM[0] != '\0') {
        cJSON_AddStringToObject(root, "room", CONFIG_DEVICE_ROOM);
    } else {
        cJSON_AddItemToObject(root, "room", cJSON_CreateNull());
    }

    cJSON *state = cJSON_CreateObject();
    if (state == NULL) {
        cJSON_Delete(root);
        return NULL;
    }

    char state_buffer[STORAGE_STATE_MAX_LEN] = {0};
    if (storage_get_state(state_buffer, sizeof(state_buffer)) == ESP_OK) {
        cJSON *parsed_state = cJSON_Parse(state_buffer);
        if (cJSON_IsObject(parsed_state)) {
            cJSON_Delete(state);
            state = parsed_state;
        } else {
            cJSON_Delete(parsed_state);
        }
    }
    cJSON_AddItemToObject(root, "state", state);

    char *body = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return body;
}

static bool parse_int64_item(const cJSON *item, int64_t *out) {
    if (item == NULL) {
        return false;
    }
    if (cJSON_IsNumber(item)) {
        *out = (int64_t)item->valuedouble;
        return true;
    }
    if (cJSON_IsString(item) && item->valuestring != NULL) {
        char *end = NULL;
        long long value = strtoll(item->valuestring, &end, 10);
        if (end != item->valuestring && *end == '\0') {
            *out = (int64_t)value;
            return true;
        }
    }
    return false;
}

static bool parse_uint64_item(const cJSON *item, uint64_t *out) {
    if (item == NULL) {
        return false;
    }
    if (cJSON_IsNumber(item)) {
        if (item->valuedouble < 0) {
            return false;
        }
        *out = (uint64_t)item->valuedouble;
        return true;
    }
    if (cJSON_IsString(item) && item->valuestring != NULL) {
        if (item->valuestring[0] == '-') {
            return false;
        }
        char *end = NULL;
        unsigned long long value = strtoull(item->valuestring, &end, 10);
        if (end != item->valuestring && *end == '\0') {
            *out = (uint64_t)value;
            return true;
        }
    }
    return false;
}

static bool parse_hello_response(const char *response, int64_t *time_out,
                                 uint64_t *offset_out) {
    cJSON *root = cJSON_Parse(response);
    if (root == NULL || !cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return false;
    }

    int64_t server_time = 0;
    uint64_t offset = 0;
    cJSON *time_item = cJSON_GetObjectItemCaseSensitive(root, "time");
    cJSON *offset_item = cJSON_GetObjectItemCaseSensitive(root, "telemetry_id_offset");

    bool ok = parse_int64_item(time_item, &server_time) && server_time > 0 &&
              parse_uint64_item(offset_item, &offset);
    cJSON_Delete(root);
    if (!ok) {
        return false;
    }

    *time_out = server_time;
    *offset_out = offset;
    return true;
}

void app_main(void) {
    if (CONFIG_USE_UDP) {
        ESP_LOGE(TAG, "USE_UDP=true is not implemented; MVP uses TCP");
        abort();
    }
    if (CONFIG_WIFI_SSID[0] == '\0') {
        ESP_LOGE(TAG, "WIFI_SSID is empty; configure it with menuconfig");
        abort();
    }
    if (CONFIG_PRIMARY_NODE[0] == '\0') {
        ESP_LOGE(TAG, "PRIMARY_NODE is empty; configure it with menuconfig");
        abort();
    }

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(storage_init());

    char primary_node[MAX_PRIMARY_NODE_LEN] = {0};
    ESP_ERROR_CHECK(storage_get_primary_node(primary_node, sizeof(primary_node)));
    ESP_LOGI(TAG, "Primary Node address: %s", primary_node);

    ESP_ERROR_CHECK(ds18b20_init(CONFIG_DS18B20_GPIO));

    char device_ip[16] = {0};
    ESP_ERROR_CHECK(wifi_connect_and_wait(device_ip, sizeof(device_ip)));

    ESP_ERROR_CHECK(health_server_start());
    err = direct_api_start();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to start direct API listener: %s", esp_err_to_name(err));
    }

    uint64_t id_offset = 0;
    int64_t server_time = 0;
    while (true) {
        char *hello_body = build_hello_body(device_ip);
        if (hello_body == NULL) {
            ESP_LOGE(TAG, "Failed to build hello body");
            vTaskDelay(pdMS_TO_TICKS(HELLO_RETRY_DELAY_MS));
            continue;
        }

        char response[MAX_HTTP_RESPONSE_LEN] = {0};
        size_t response_len = 0;
        int status_code = 0;
        err = device_http_post(primary_node, NODE_PORT, "/hello", hello_body,
                               response, sizeof(response), &response_len, &status_code);
        cJSON_free(hello_body);

        if (err == ESP_OK && status_code == 200 &&
            parse_hello_response(response, &server_time, &id_offset)) {
            set_device_time(server_time);
            ESP_LOGI(TAG, "hello accepted; time=%lld telemetry_id_offset=%llu",
                     (long long)server_time, (unsigned long long)id_offset);
            break;
        }

        ESP_LOGW(TAG, "hello failed (error=%s, status=%d), retrying in %d ms",
                 esp_err_to_name(err), status_code, HELLO_RETRY_DELAY_MS);
        vTaskDelay(pdMS_TO_TICKS(HELLO_RETRY_DELAY_MS));
    }

    telemetry_init();
    uint64_t next_sequence = 0;

    while (true) {
        TickType_t cycle_start = xTaskGetTickCount();

        int16_t temperature_tenths = 0;
        esp_err_t read_err = ds18b20_read_temperature_tenths(&temperature_tenths);
        if (read_err == ESP_OK) {
            int64_t now = (int64_t)time(NULL);
            uint64_t packet_id = id_offset + next_sequence;
            next_sequence++;
            telemetry_enqueue(packet_id, temperature_tenths, now);
            ESP_LOGI(TAG, "measured id=%llu temperature_tenths=%d cat=%lld",
                     (unsigned long long)packet_id, (int)temperature_tenths,
                     (long long)now);
        } else {
            ESP_LOGW(TAG, "DS18B20 read failed: %s", esp_err_to_name(read_err));
        }

        if (telemetry_count() > 0) {
            char *body = telemetry_build_body();
            if (body == NULL) {
                ESP_LOGE(TAG, "Failed to build telemetry body");
            } else {
                int status_code = 0;
                err = device_http_post(primary_node, NODE_PORT, "/telemetry", body,
                                       NULL, 0, NULL, &status_code);
                cJSON_free(body);
                if (err == ESP_OK && status_code == 200) {
                    telemetry_clear();
                } else {
                    ESP_LOGW(TAG, "telemetry failed (error=%s, status=%d), queued=%u",
                             esp_err_to_name(err), status_code,
                             (unsigned)telemetry_count());
                }
            }
        }

        TickType_t interval_ticks =
            pdMS_TO_TICKS((uint32_t)CONFIG_TELEMETRY_INTERVAL_SECONDS * 1000U);
        TickType_t elapsed_ticks = xTaskGetTickCount() - cycle_start;
        if (elapsed_ticks < interval_ticks) {
            vTaskDelay(interval_ticks - elapsed_ticks);
        }
    }
}
