#include "device_http.h"

#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "esp_http_client.h"
#include "esp_log.h"

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
} response_capture_t;

static const char *TAG = "device_http";

static esp_err_t http_event_handler(esp_http_client_event_t *event) {
    response_capture_t *capture = (response_capture_t *)event->user_data;

    if (event->event_id == HTTP_EVENT_ON_DATA && capture != NULL &&
        capture->buffer != NULL && capture->capacity > 0 && event->data_len > 0) {
        size_t available = capture->capacity - 1 - capture->length;
        size_t copy_len = (size_t)event->data_len;
        if (copy_len > available) {
            copy_len = available;
        }
        if (copy_len > 0) {
            memcpy(capture->buffer + capture->length, event->data, copy_len);
            capture->length += copy_len;
        }
    }
    return ESP_OK;
}

esp_err_t device_http_post(const char *host, int port, const char *path,
                           const char *body, char *response,
                           size_t response_size, size_t *response_len,
                           int *status_code) {
    if (host == NULL || path == NULL || body == NULL || status_code == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    char url[256];
    int written;
    if (strchr(host, ':') != NULL && host[0] != '[') {
        written = snprintf(url, sizeof(url), "http://[%s]:%d%s", host, port, path);
    } else {
        written = snprintf(url, sizeof(url), "http://%s:%d%s", host, port, path);
    }
    if (written < 0 || (size_t)written >= sizeof(url)) {
        return ESP_ERR_INVALID_SIZE;
    }

    response_capture_t capture = {
        .buffer = response,
        .capacity = response_size,
        .length = 0,
    };
    if (response != NULL && response_size > 0) {
        response[0] = '\0';
    }
    if (response_len != NULL) {
        *response_len = 0;
    }
    *status_code = 0;

    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = HTTP_TIMEOUT_MS,
        .event_handler = http_event_handler,
        .user_data = &capture,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err = esp_http_client_set_header(client, "Content-Type", "application/json");
    if (err != ESP_OK) {
        esp_http_client_cleanup(client);
        return err;
    }
    err = esp_http_client_set_header(client, "Connection", "close");
    if (err != ESP_OK) {
        esp_http_client_cleanup(client);
        return err;
    }

    err = esp_http_client_set_post_field(client, body, (int)strlen(body));
    if (err != ESP_OK) {
        esp_http_client_cleanup(client);
        return err;
    }

    err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        *status_code = esp_http_client_get_status_code(client);
        if (response != NULL && response_size > 0) {
            response[capture.length] = '\0';
        }
        if (response_len != NULL) {
            *response_len = capture.length;
        }
    } else {
        ESP_LOGW(TAG, "HTTP POST %s failed: %s", url, esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}
