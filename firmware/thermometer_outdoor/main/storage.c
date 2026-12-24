#include "storage.h"

#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "esp_err.h"
#include "esp_log.h"
#include "nvs.h"
#include "sdkconfig.h"

#define NVS_NAMESPACE "open_iot"
#define KEY_PRIMARY_NODE "primary_node"
#define KEY_STATE "state"

static const char *TAG = "storage";
static nvs_handle_t s_nvs;

esp_err_t storage_init(void) {
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace: %s", esp_err_to_name(err));
        return err;
    }

    char primary_node[MAX_PRIMARY_NODE_LEN] = {0};
    size_t primary_node_len = sizeof(primary_node);
    err = nvs_get_str(s_nvs, KEY_PRIMARY_NODE, primary_node, &primary_node_len);
    if (err == ESP_ERR_NVS_NOT_FOUND || (err == ESP_OK && primary_node[0] == '\0')) {
        if (CONFIG_PRIMARY_NODE[0] == '\0') {
            ESP_LOGE(TAG, "PRIMARY_NODE is empty; configure it with menuconfig");
            return ESP_ERR_INVALID_STATE;
        }
        err = nvs_set_str(s_nvs, KEY_PRIMARY_NODE, CONFIG_PRIMARY_NODE);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to store primary Node fallback: %s", esp_err_to_name(err));
            return err;
        }
        ESP_LOGI(TAG, "Stored compiled primary Node fallback in NVS");
    } else if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read primary Node from NVS: %s", esp_err_to_name(err));
        return err;
    }

    char state[STORAGE_STATE_MAX_LEN] = {0};
    size_t state_len = sizeof(state);
    err = nvs_get_str(s_nvs, KEY_STATE, state, &state_len);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = nvs_set_str(s_nvs, KEY_STATE, "{}");
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to store initial state: %s", esp_err_to_name(err));
            return err;
        }
    } else if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read state from NVS: %s", esp_err_to_name(err));
        return err;
    }

    return nvs_commit(s_nvs);
}

esp_err_t storage_get_primary_node(char *out, size_t out_len) {
    if (out == NULL || out_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t len = out_len;
    return nvs_get_str(s_nvs, KEY_PRIMARY_NODE, out, &len);
}

esp_err_t storage_get_state(char *out, size_t out_len) {
    if (out == NULL || out_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t len = out_len;
    return nvs_get_str(s_nvs, KEY_STATE, out, &len);
}
