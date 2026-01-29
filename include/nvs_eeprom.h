/**
 * @file nvs_eeprom.h
 * @brief Arduino-style EEPROM API backed by ESP-IDF NVS
 *
 * Provides familiar EEPROM-like interface for persistent storage.
 * Data is stored in NVS flash and survives power cycles.
 *
 * @author Olaifa Oluwadara Daniel
 * @license MIT
 */

#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Core API
 * ========================================================================== */

/**
 * @brief Initialize EEPROM storage
 *
 * Must be called before any read/write operations.
 *
 * @param size Number of bytes to reserve (max 4096 recommended)
 * @return true on success, false on failure
 */
bool nvs_eeprom_begin(size_t size);

/**
 * @brief Read a byte from EEPROM
 *
 * @param address Byte address (0 to size-1)
 * @return Byte value, or 0xFF if address out of range
 */
uint8_t nvs_eeprom_read(size_t address);

/**
 * @brief Write a byte to EEPROM
 *
 * Changes are buffered in RAM until commit() is called.
 *
 * @param address Byte address (0 to size-1)
 * @param value Byte value to write
 */
void nvs_eeprom_write(size_t address, uint8_t value);

/**
 * @brief Read a block of data from EEPROM
 *
 * @param address Start address
 * @param data Buffer to read into
 * @param len Number of bytes to read
 * @return Number of bytes read
 */
size_t nvs_eeprom_readBytes(size_t address, void *data, size_t len);

/**
 * @brief Write a block of data to EEPROM
 *
 * @param address Start address
 * @param data Data to write
 * @param len Number of bytes to write
 * @return Number of bytes written
 */
size_t nvs_eeprom_writeBytes(size_t address, const void *data, size_t len);

/**
 * @brief Commit changes to flash
 *
 * Writes buffered data to NVS. Call after write operations.
 *
 * @return true on success, false on failure
 */
bool nvs_eeprom_commit(void);

/**
 * @brief Close EEPROM and free resources
 */
void nvs_eeprom_end(void);

/**
 * @brief Get EEPROM size
 *
 * @return Size in bytes, or 0 if not initialized
 */
size_t nvs_eeprom_length(void);

/* ============================================================================
 * Convenience Macros
 * ========================================================================== */

/**
 * @brief Read any type from EEPROM
 *
 * @param addr Start address
 * @param data Variable to read into
 *
 * Example:
 *   int32_t myValue;
 *   NVS_EEPROM_GET(0, myValue);
 */
#define NVS_EEPROM_GET(addr, data) \
    nvs_eeprom_readBytes((addr), &(data), sizeof(data))

/**
 * @brief Write any type to EEPROM
 *
 * @param addr Start address
 * @param data Variable to write
 *
 * Example:
 *   int32_t myValue = 12345;
 *   NVS_EEPROM_PUT(0, myValue);
 *   nvs_eeprom_commit();
 */
#define NVS_EEPROM_PUT(addr, data) \
    nvs_eeprom_writeBytes((addr), &(data), sizeof(data))

#ifdef __cplusplus
}

/* ============================================================================
 * C++ Class Wrapper (Optional)
 * ========================================================================== */

/**
 * @brief Arduino-compatible EEPROM class
 *
 * Usage:
 *   NVS_EEPROM EEPROM;
 *   EEPROM.begin(512);
 *   EEPROM.write(0, 42);
 *   EEPROM.commit();
 */
class NVS_EEPROM {
public:
    bool begin(size_t size)                 { return nvs_eeprom_begin(size); }
    uint8_t read(size_t addr)               { return nvs_eeprom_read(addr); }
    void write(size_t addr, uint8_t val)    { nvs_eeprom_write(addr, val); }
    bool commit()                           { return nvs_eeprom_commit(); }
    void end()                              { nvs_eeprom_end(); }
    size_t length()                         { return nvs_eeprom_length(); }

    template<typename T>
    T& get(size_t addr, T& data) {
        nvs_eeprom_readBytes(addr, &data, sizeof(T));
        return data;
    }

    template<typename T>
    const T& put(size_t addr, const T& data) {
        nvs_eeprom_writeBytes(addr, &data, sizeof(T));
        return data;
    }
};

#endif /* __cplusplus */
