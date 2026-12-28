#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "app_config.h"
#include "device_http.h"
#include "direct_api.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "health_server.h"
#include "json_util.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "sht40.h"
#include "storage.h"
#include "telemetry.h"
#include "wifi.h"

static const char *TAG = "thermometer_indoor";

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
    json_buffer_t buffer = {0};
    if (!json_buffer_init(&buffer)) {
        return NULL;
    }

    bool ok = json_buffer_appendf(&buffer, "{\"id\":%d,\"ip\":", CONFIG_DEVICE_ID) &&
              json_buffer_append_string(&buffer, ip) &&
              json_buffer_append(&buffer, ",\"name\":") &&
              json_buffer_append_string(&buffer, CONFIG_DEVICE_NAME) &&
              json_buffer_append(&buffer, ",\"kind\":") &&
              json_buffer_append_string(&buffer, CONFIG_DEVICE_KIND) &&
              json_buffer_append(&buffer, ",\"room\":");
    if (ok) {
        if (CONFIG_DEVICE_ROOM[0] != '\0') {
            ok = json_buffer_append_string(&buffer, CONFIG_DEVICE_ROOM);
        } else {
            ok = json_buffer_append(&buffer, "null");
        }
    }
    if (ok) {
        ok = json_buffer_append(&buffer, "}");
    }

    if (!ok) {
        json_buffer_free(&buffer);
        return NULL;
    }
    return buffer.data;
}

static bool parse_hello_response(const char *response, int64_t *time_out) {
    int64_t server_time = 0;
    if (!json_get_int64(response, "time", &server_time) || server_time <= 0) {
        return false;
    }

    *time_out = server_time;
    return true;
}

static esp_err_t post_to_primary_node(const char *primary_node_ipv4,
                                      const char *primary_node_ipv6,
                                      const char *path, const char *body,
                                      char *response, size_t response_size,
                                      size_t *response_len, int *status_code) {
    if (status_code == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *status_code = 0;

    const char *hosts[2] = {primary_node_ipv4, primary_node_ipv6};
    esp_err_t last_err = ESP_ERR_INVALID_STATE;
    int last_status = 0;
    bool tried = false;

    for (size_t i = 0; i < 2; i++) {
        if (hosts[i] == NULL || hosts[i][0] == '\0') {
            continue;
        }
        tried = true;
        int status = 0;
        esp_err_t err = device_http_post(hosts[i], NODE_PORT, path, body,
                                         response, response_size, response_len,
                                         &status);
        last_err = err;
        last_status = status;
        if (err == ESP_OK && status == 200) {
            *status_code = status;
            return ESP_OK;
        }
    }

    if (!tried) {
        return ESP_ERR_INVALID_STATE;
    }
    *status_code = last_status;
    return last_err;
}

void app_main(void) {
#if defined(CONFIG_USE_UDP) && CONFIG_USE_UDP
    ESP_LOGE(TAG, "USE_UDP=true is not implemented; MVP uses TCP");
    abort();
#endif
    if (CONFIG_WIFI_SSID[0] == '\0') {
        ESP_LOGE(TAG, "WIFI_SSID is empty; configure it with menuconfig");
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
    char primary_node_ipv6[MAX_PRIMARY_NODE_LEN] = {0};
    ESP_ERROR_CHECK(storage_get_primary_node(primary_node, sizeof(primary_node)));
    ESP_ERROR_CHECK(storage_get_primary_node_ipv6(primary_node_ipv6,
                                                  sizeof(primary_node_ipv6)));
    if (primary_node[0] == '\0' && primary_node_ipv6[0] == '\0') {
        ESP_LOGE(TAG, "Both NODE_IPV4 and NODE_IPV6 are empty");
        abort();
    }
    ESP_LOGI(TAG, "Primary Node IPv4: %s",
             primary_node[0] != '\0' ? primary_node : "(none)");
    ESP_LOGI(TAG, "Primary Node IPv6: %s",
             primary_node_ipv6[0] != '\0' ? primary_node_ipv6 : "(none)");

    ESP_ERROR_CHECK(sht40_init(CONFIG_SHT40_SDA_GPIO, CONFIG_SHT40_SCL_GPIO));

    network_addresses_t addresses = {0};
    ESP_ERROR_CHECK(wifi_connect_and_wait(primary_node, primary_node_ipv6, &addresses));
    const char *device_ip = addresses.ipv4[0] != '\0' ? addresses.ipv4 : addresses.ipv6;
    if (device_ip[0] == '\0') {
        ESP_LOGE(TAG, "Device has no IPv4 or IPv6 address");
        abort();
    }

    ESP_ERROR_CHECK(health_server_start());
    err = direct_api_start();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to start direct API listener: %s", esp_err_to_name(err));
    }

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
        err = post_to_primary_node(primary_node, primary_node_ipv6, "/hello", hello_body,
                                   response, sizeof(response), &response_len, &status_code);
        free(hello_body);

        if (err == ESP_OK && status_code == 200 &&
            parse_hello_response(response, &server_time)) {
            set_device_time(server_time);
            ESP_LOGI(TAG, "hello accepted; time=%lld", (long long)server_time);
            break;
        }

        ESP_LOGW(TAG, "hello failed (error=%s, status=%d), retrying in %d ms",
                 esp_err_to_name(err), status_code, HELLO_RETRY_DELAY_MS);
        vTaskDelay(pdMS_TO_TICKS(HELLO_RETRY_DELAY_MS));
    }

    telemetry_init();

    while (true) {
        TickType_t cycle_start = xTaskGetTickCount();

        int16_t temperature_tenths = 0;
        int16_t humidity_percent = 0;
        esp_err_t read_err = sht40_read_temperature_humidity(&temperature_tenths,
                                                             &humidity_percent);
        if (read_err == ESP_OK) {
            struct timeval tv;
            gettimeofday(&tv, NULL);
            int64_t now = (int64_t)tv.tv_sec * 1000000 + (int64_t)tv.tv_usec;
            telemetry_enqueue(temperature_tenths, humidity_percent, now);
            ESP_LOGI(TAG,
                     "measured temperature_tenths=%d humidity_percent=%d cat=%lld",
                     (int)temperature_tenths, (int)humidity_percent, (long long)now);
        } else {
            ESP_LOGW(TAG, "SHT40 read failed: %s", esp_err_to_name(read_err));
        }

        if (telemetry_count() > 0) {
            char *body = telemetry_build_body();
            if (body == NULL) {
                ESP_LOGE(TAG, "Failed to build telemetry body");
            } else {
                int status_code = 0;
                err = post_to_primary_node(primary_node, primary_node_ipv6, "/telemetry", body,
                                           NULL, 0, NULL, &status_code);
                free(body);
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
            pdMS_TO_TICKS((uint32_t)CONFIG_TEL_INTERVAL * 1000U);
        TickType_t elapsed_ticks = xTaskGetTickCount() - cycle_start;
        if (elapsed_ticks < interval_ticks) {
            vTaskDelay(interval_ticks - elapsed_ticks);
        }
    }
}
