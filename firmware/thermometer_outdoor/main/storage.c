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
#define KEY_PRIMARY_NODE_IPV6 "primary_node_ipv6"
#define KEY_STATE "state"

static const char *TAG = "storage";
static nvs_handle_t s_nvs;

static esp_err_t init_primary_node_key(const char *key, const char *fallback, const char *label) {
    char value[MAX_PRIMARY_NODE_LEN] = {0};
    size_t value_len = sizeof(value);
    esp_err_t err = nvs_get_str(s_nvs, key, value, &value_len);
    if (err == ESP_OK && value[0] != '\0') {
        return ESP_OK;
    }
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "Failed to read %s from NVS: %s", label, esp_err_to_name(err));
        return err;
    }
    if (fallback[0] == '\0') {
        return ESP_OK;
    }

    err = nvs_set_str(s_nvs, key, fallback);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to store %s fallback: %s", label, esp_err_to_name(err));
        return err;
    }
    ESP_LOGI(TAG, "Stored compiled %s fallback in NVS", label);
    return ESP_OK;
}

static esp_err_t get_primary_node_key(const char *key, char *out, size_t out_len) {
    if (out == NULL || out_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t len = out_len;
    esp_err_t err = nvs_get_str(s_nvs, key, out, &len);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        out[0] = '\0';
        return ESP_OK;
    }
    return err;
}

esp_err_t storage_init(void) {
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace: %s", esp_err_to_name(err));
        return err;
    }

    err = init_primary_node_key(KEY_PRIMARY_NODE, CONFIG_PRIMARY_NODE, "PRIMARY_NODE");
    if (err != ESP_OK) {
        return err;
    }
    err = init_primary_node_key(KEY_PRIMARY_NODE_IPV6, CONFIG_PRIMARY_NODE_IPV6,
                                "PRIMARY_NODE_IPV6");
    if (err != ESP_OK) {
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
    return get_primary_node_key(KEY_PRIMARY_NODE, out, out_len);
}

esp_err_t storage_get_primary_node_ipv6(char *out, size_t out_len) {
    return get_primary_node_key(KEY_PRIMARY_NODE_IPV6, out, out_len);
}

esp_err_t storage_get_state(char *out, size_t out_len) {
    if (out == NULL || out_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t len = out_len;
    return nvs_get_str(s_nvs, KEY_STATE, out, &len);
}
