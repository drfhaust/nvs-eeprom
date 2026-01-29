/**
 * @file nvs_eeprom.c
 * @brief Arduino-style EEPROM API backed by ESP-IDF NVS
 *
 * @author Olaifa Oluwadara Daniel
 * @license MIT
 */

#include "nvs_eeprom.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "nvs_eeprom";
static const char *NVS_NAMESPACE = "eeprom";
static const char *NVS_KEY = "data";

static nvs_handle_t s_nvs_handle = 0;
static uint8_t *s_buffer = NULL;
static size_t s_size = 0;
static bool s_initialized = false;

bool nvs_eeprom_begin(size_t size)
{
    if (s_initialized) {
        ESP_LOGW(TAG, "Already initialized");
        return true;
    }

    if (size == 0 || size > 16384) {
        ESP_LOGE(TAG, "Invalid size: %u (max 16384)", (unsigned)size);
        return false;
    }

    // Initialize NVS
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition issue, erasing...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS init failed: %s", esp_err_to_name(err));
        return false;
    }

    // Open NVS handle
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS open failed: %s", esp_err_to_name(err));
        return false;
    }

    // Allocate buffer
    s_buffer = (uint8_t *)malloc(size);
    if (!s_buffer) {
        ESP_LOGE(TAG, "Failed to allocate %u bytes", (unsigned)size);
        nvs_close(s_nvs_handle);
        return false;
    }

    // Try to load existing data
    size_t stored_size = 0;
    err = nvs_get_blob(s_nvs_handle, NVS_KEY, NULL, &stored_size);

    if (err == ESP_OK && stored_size == size) {
        // Load existing data
        nvs_get_blob(s_nvs_handle, NVS_KEY, s_buffer, &stored_size);
        ESP_LOGI(TAG, "Loaded %u bytes from NVS", (unsigned)size);
    } else {
        // Initialize with 0xFF (like real EEPROM)
        memset(s_buffer, 0xFF, size);
        ESP_LOGI(TAG, "Initialized %u bytes (new)", (unsigned)size);
    }

    s_size = size;
    s_initialized = true;

    return true;
}

uint8_t nvs_eeprom_read(size_t address)
{
    if (!s_initialized || address >= s_size) {
        return 0xFF;
    }
    return s_buffer[address];
}

void nvs_eeprom_write(size_t address, uint8_t value)
{
    if (!s_initialized || address >= s_size) {
        return;
    }
    s_buffer[address] = value;
}

size_t nvs_eeprom_readBytes(size_t address, void *data, size_t len)
{
    if (!s_initialized || !data || address >= s_size) {
        return 0;
    }

    size_t available = s_size - address;
    size_t to_read = (len < available) ? len : available;

    memcpy(data, s_buffer + address, to_read);
    return to_read;
}

size_t nvs_eeprom_writeBytes(size_t address, const void *data, size_t len)
{
    if (!s_initialized || !data || address >= s_size) {
        return 0;
    }

    size_t available = s_size - address;
    size_t to_write = (len < available) ? len : available;

    memcpy(s_buffer + address, data, to_write);
    return to_write;
}

bool nvs_eeprom_commit(void)
{
    if (!s_initialized) {
        return false;
    }

    esp_err_t err = nvs_set_blob(s_nvs_handle, NVS_KEY, s_buffer, s_size);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS set_blob failed: %s", esp_err_to_name(err));
        return false;
    }

    err = nvs_commit(s_nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS commit failed: %s", esp_err_to_name(err));
        return false;
    }

    ESP_LOGD(TAG, "Committed %u bytes to NVS", (unsigned)s_size);
    return true;
}

void nvs_eeprom_end(void)
{
    if (!s_initialized) {
        return;
    }

    nvs_close(s_nvs_handle);

    if (s_buffer) {
        free(s_buffer);
        s_buffer = NULL;
    }

    s_size = 0;
    s_initialized = false;

    ESP_LOGI(TAG, "Closed");
}

size_t nvs_eeprom_length(void)
{
    return s_size;
}
