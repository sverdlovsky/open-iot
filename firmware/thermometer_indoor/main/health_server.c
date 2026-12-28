#include "health_server.h"

#include "app_config.h"
#include "esp_http_server.h"
#include "esp_log.h"

static const char *TAG = "health_server";

static esp_err_t health_get_handler(httpd_req_t *req) {
    httpd_resp_set_status(req, "200 OK");
    return httpd_resp_send(req, NULL, 0);
}

esp_err_t health_server_start(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = DEVICE_HEALTH_PORT;
    config.stack_size = 4096;
    config.max_uri_handlers = 4;

    httpd_handle_t server = NULL;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start health server: %s", esp_err_to_name(err));
        return err;
    }

    httpd_uri_t health_uri = {
        .uri = "/health",
        .method = HTTP_GET,
        .handler = health_get_handler,
        .user_ctx = NULL,
    };
    err = httpd_register_uri_handler(server, &health_uri);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register /health handler: %s", esp_err_to_name(err));
        httpd_stop(server);
        return err;
    }

    ESP_LOGI(TAG, "Health endpoint listening on port %d", DEVICE_HEALTH_PORT);
    return ESP_OK;
}
