#include "sht40.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SHT40_I2C_ADDRESS 0x44
#define SHT40_I2C_SPEED_HZ 100000
#define SHT40_I2C_TIMEOUT_MS 100
#define SHT40_CMD_MEASURE_HIGH_PRECISION 0xFD
#define SHT40_MEASUREMENT_DELAY_MS 10

static const char *TAG = "sht40";
static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_device;

static uint8_t sht40_crc8(const uint8_t *data, size_t len) {
    uint8_t crc = 0xFF;

    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++) {
            if ((crc & 0x80) != 0) {
                crc = (uint8_t)((crc << 1) ^ 0x31);
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

esp_err_t sht40_init(int sda_gpio, int scl_gpio) {
    if (sda_gpio < 0 || scl_gpio < 0) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = sda_gpio,
        .scl_io_num = scl_gpio,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    esp_err_t err = i2c_new_master_bus(&bus_config, &s_bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create I2C bus on SDA %d, SCL %d: %s",
                 sda_gpio, scl_gpio, esp_err_to_name(err));
        s_bus = NULL;
        return err;
    }

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = SHT40_I2C_ADDRESS,
        .scl_speed_hz = SHT40_I2C_SPEED_HZ,
    };
    err = i2c_master_bus_add_device(s_bus, &device_config, &s_device);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add SHT40 I2C device: %s", esp_err_to_name(err));
        i2c_del_master_bus(s_bus);
        s_bus = NULL;
        s_device = NULL;
        return err;
    }

    ESP_LOGI(TAG, "SHT40 configured on SDA GPIO %d, SCL GPIO %d", sda_gpio, scl_gpio);
    return ESP_OK;
}

esp_err_t sht40_read_temperature_humidity(int16_t *out_temperature_tenths,
                                          int16_t *out_humidity_percent) {
    if (s_device == NULL || out_temperature_tenths == NULL ||
        out_humidity_percent == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t command = SHT40_CMD_MEASURE_HIGH_PRECISION;
    esp_err_t err = i2c_master_transmit(s_device, &command, sizeof(command),
                                        SHT40_I2C_TIMEOUT_MS);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to send measurement command: %s", esp_err_to_name(err));
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(SHT40_MEASUREMENT_DELAY_MS));

    uint8_t data[6] = {0};
    err = i2c_master_receive(s_device, data, sizeof(data), SHT40_I2C_TIMEOUT_MS);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to read measurement data: %s", esp_err_to_name(err));
        return err;
    }

    if (sht40_crc8(&data[0], 2) != data[2] || sht40_crc8(&data[3], 2) != data[5]) {
        ESP_LOGW(TAG, "Measurement CRC mismatch");
        return ESP_ERR_INVALID_CRC;
    }

    ESP_LOGD(TAG, "Raw bytes: %02x %02x %02x %02x %02x %02x",
             (unsigned)data[0], (unsigned)data[1], (unsigned)data[2],
             (unsigned)data[3], (unsigned)data[4], (unsigned)data[5]);

    uint16_t raw_temperature = (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
    uint16_t raw_humidity = (uint16_t)(((uint16_t)data[3] << 8) | data[4]);

    float temperature = -45.0f + 175.0f * (float)raw_temperature / 65535.0f;
    float humidity = -6.0f + 125.0f * (float)raw_humidity / 65535.0f;

    if (temperature < -40.0f || temperature > 125.0f) {
        ESP_LOGW(TAG, "Temperature out of range: %.2f", (double)temperature);
        return ESP_ERR_INVALID_RESPONSE;
    }
    if (humidity < 0.0f) {
        humidity = 0.0f;
    } else if (humidity > 100.0f) {
        humidity = 100.0f;
    }

    *out_temperature_tenths = (int16_t)lroundf(temperature * 10.0f);
    *out_humidity_percent = (int16_t)lroundf(humidity);
    return ESP_OK;
}
