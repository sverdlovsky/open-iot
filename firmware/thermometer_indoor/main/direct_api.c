#include "direct_api.h"

#include <string.h>
#include <unistd.h>

#include "app_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"

static const char *TAG = "direct_api";

static void direct_api_task(void *arg) {
    int listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (listen_socket < 0) {
        ESP_LOGE(TAG, "Failed to create direct API socket");
        vTaskDelete(NULL);
        return;
    }

    int reuse = 1;
    setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(DEVICE_DIRECT_PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listen_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) != 0) {
        ESP_LOGE(TAG, "Failed to bind direct API port %d", DEVICE_DIRECT_PORT);
        close(listen_socket);
        vTaskDelete(NULL);
        return;
    }

    if (listen(listen_socket, 4) != 0) {
        ESP_LOGE(TAG, "Failed to listen on direct API port %d", DEVICE_DIRECT_PORT);
        close(listen_socket);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Direct API port %d is open; no direct requests are defined for this kind yet",
             DEVICE_DIRECT_PORT);

    while (true) {
        struct sockaddr_in client_addr;
        socklen_t client_addr_len = sizeof(client_addr);
        int client_socket = accept(listen_socket, (struct sockaddr *)&client_addr,
                                   &client_addr_len);
        if (client_socket < 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        ESP_LOGD(TAG, "Closing unsupported direct API connection");
        close(client_socket);
    }
}

esp_err_t direct_api_start(void) {
    BaseType_t created = xTaskCreate(direct_api_task, "direct_api", 3072, NULL, 4, NULL);
    return created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
