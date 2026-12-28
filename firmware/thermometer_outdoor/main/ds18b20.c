#include "ds18b20.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define OW_CMD_SKIP_ROM 0xCC
#define OW_CMD_CONVERT_T 0x44
#define OW_CMD_READ_SCRATCHPAD 0xBE

static const char *TAG = "ds18b20";
static int s_pin = -1;
static portMUX_TYPE s_ow_mux = portMUX_INITIALIZER_UNLOCKED;

static bool ow_reset(void) {
    bool presence;

    portENTER_CRITICAL(&s_ow_mux);
    gpio_set_level(s_pin, 0);
    esp_rom_delay_us(480);
    gpio_set_level(s_pin, 1);
    esp_rom_delay_us(70);
    presence = (gpio_get_level(s_pin) == 0);
    esp_rom_delay_us(410);
    portEXIT_CRITICAL(&s_ow_mux);

    return presence;
}

static void ow_write_bit(bool bit) {
    portENTER_CRITICAL(&s_ow_mux);
    gpio_set_level(s_pin, 0);
    esp_rom_delay_us(2);
    if (bit) {
        gpio_set_level(s_pin, 1);
        esp_rom_delay_us(65);
    } else {
        esp_rom_delay_us(60);
        gpio_set_level(s_pin, 1);
        esp_rom_delay_us(5);
    }
    portEXIT_CRITICAL(&s_ow_mux);
}

static bool ow_read_bit(void) {
    bool bit;

    portENTER_CRITICAL(&s_ow_mux);
    gpio_set_level(s_pin, 0);
    esp_rom_delay_us(2);
    gpio_set_level(s_pin, 1);
    esp_rom_delay_us(10);
    bit = (gpio_get_level(s_pin) != 0);
    esp_rom_delay_us(55);
    portEXIT_CRITICAL(&s_ow_mux);

    return bit;
}

static void ow_write_byte(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        ow_write_bit((byte & (1U << i)) != 0);
    }
}

static uint8_t ow_read_byte(void) {
    uint8_t byte = 0;

    for (int i = 0; i < 8; i++) {
        if (ow_read_bit()) {
            byte |= (uint8_t)(1U << i);
        }
    }
    return byte;
}

static uint8_t ow_crc8(const uint8_t *data, size_t len) {
    uint8_t crc = 0;

    for (size_t i = 0; i < len; i++) {
        uint8_t byte = data[i];
        for (int bit = 0; bit < 8; bit++) {
            if ((crc ^ byte) & 0x01) {
                crc = (uint8_t)((crc >> 1) ^ 0x8C);
            } else {
                crc >>= 1;
            }
            byte >>= 1;
        }
    }
    return crc;
}

esp_err_t ds18b20_init(int gpio_num) {
    if (gpio_num < 0) {
        return ESP_ERR_INVALID_ARG;
    }

    gpio_config_t io_config = {
        .pin_bit_mask = (1ULL << gpio_num),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&io_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure GPIO %d: %s", gpio_num, esp_err_to_name(err));
        return err;
    }

    s_pin = gpio_num;
    gpio_set_level(s_pin, 1);
    ESP_LOGI(TAG, "DS18B20 configured on GPIO %d", gpio_num);
    return ESP_OK;
}

esp_err_t ds18b20_read_temperature_tenths(int16_t *out_tenths) {
    if (s_pin < 0 || out_tenths == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!ow_reset()) {
        ESP_LOGW(TAG, "No presence pulse on 1-Wire bus");
        return ESP_ERR_NOT_FOUND;
    }
    ow_write_byte(OW_CMD_SKIP_ROM);
    ow_write_byte(OW_CMD_CONVERT_T);

    vTaskDelay(pdMS_TO_TICKS(800));

    if (!ow_reset()) {
        return ESP_ERR_NOT_FOUND;
    }
    ow_write_byte(OW_CMD_SKIP_ROM);
    ow_write_byte(OW_CMD_READ_SCRATCHPAD);

    uint8_t scratchpad[9] = {0};
    for (size_t i = 0; i < sizeof(scratchpad); i++) {
        scratchpad[i] = ow_read_byte();
    }

    if (ow_crc8(scratchpad, 8) != scratchpad[8]) {
        ESP_LOGW(TAG, "Scratchpad CRC mismatch");
        return ESP_ERR_INVALID_CRC;
    }

    ESP_LOGD(TAG,
             "Scratchpad: %02x %02x %02x %02x %02x %02x %02x %02x crc=%02x config=%02x",
             (unsigned)scratchpad[0], (unsigned)scratchpad[1],
             (unsigned)scratchpad[2], (unsigned)scratchpad[3],
             (unsigned)scratchpad[4], (unsigned)scratchpad[5],
             (unsigned)scratchpad[6], (unsigned)scratchpad[7],
             (unsigned)scratchpad[8], (unsigned)scratchpad[4]);

    int16_t raw = (int16_t)(((uint16_t)scratchpad[1] << 8) | scratchpad[0]);
    double celsius = (double)raw * 0.0625;
    if (celsius < -55.0 || celsius > 125.0) {
        ESP_LOGW(TAG, "Temperature out of range: %.2f", celsius);
        return ESP_ERR_INVALID_RESPONSE;
    }

    *out_tenths = (int16_t)lround(celsius * 10.0);
    return ESP_OK;
}
