/**
 * @file main.c
 * @brief nvs-eeprom boot counter example
 */

#include <stdio.h>
#include "esp_log.h"
#include "nvs_eeprom.h"

static const char *TAG = "example";

#define BOOT_COUNT_ADDR  0
#define CONFIG_ADDR      8

typedef struct {
    uint8_t brightness;
    uint8_t volume;
    uint16_t timeout;
} config_t;

void app_main(void)
{
    ESP_LOGI(TAG, "nvs-eeprom example");

    // Initialize EEPROM (64 bytes)
    if (!nvs_eeprom_begin(64)) {
        ESP_LOGE(TAG, "Failed to initialize EEPROM!");
        return;
    }

    ESP_LOGI(TAG, "EEPROM size: %u bytes", (unsigned)nvs_eeprom_length());

    // Read and increment boot counter
    uint32_t boot_count = 0;
    NVS_EEPROM_GET(BOOT_COUNT_ADDR, boot_count);

    boot_count++;
    ESP_LOGI(TAG, "Boot count: %lu", boot_count);

    NVS_EEPROM_PUT(BOOT_COUNT_ADDR, boot_count);
    nvs_eeprom_commit();

    // Read/write a config struct
    config_t cfg;
    NVS_EEPROM_GET(CONFIG_ADDR, cfg);

    if (cfg.brightness == 0xFF) {
        // First run - set defaults
        ESP_LOGI(TAG, "First run, setting default config");
        cfg.brightness = 128;
        cfg.volume = 50;
        cfg.timeout = 3000;
        NVS_EEPROM_PUT(CONFIG_ADDR, cfg);
        nvs_eeprom_commit();
    }

    ESP_LOGI(TAG, "Config: brightness=%u, volume=%u, timeout=%u",
             cfg.brightness, cfg.volume, cfg.timeout);

    // Byte-level access
    nvs_eeprom_write(30, 0xAB);
    nvs_eeprom_commit();
    uint8_t val = nvs_eeprom_read(30);
    ESP_LOGI(TAG, "Byte at 30: 0x%02X", val);

    ESP_LOGI(TAG, "Done! Reboot to see counter increment.");
}
