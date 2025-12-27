/**
 * BLE Log Component
 *
 * Logs BLE scan events to a file for field data collection and analysis.
 * Features:
 * - Writes to SPIFFS or SD card
 * - Size-capped with rotation
 * - Serial streaming/dump capability
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

// Maximum log file size (8MB - stops logging when full)
// SPIFFS partition is ~12.75MB so this leaves room for other data
#define BLE_LOG_MAX_SIZE (8 * 1024 * 1024)

// Log file name
#define BLE_LOG_FILE      "/ble_scan.log"

/**
 * Initialize BLE logging system.
 * Must be called after storage_init().
 */
esp_err_t ble_log_init(void);

/**
 * Log a BLE scan event with full feature data.
 * Format: timestamp_ms,addr,addr_type,event_type,rssi,mfr_id,name,hash,appearance,svc_uuids,mfr_hex
 *
 * @param addr MAC address (6 bytes)
 * @param addr_type Address type (public/random)
 * @param event_type BLE advertisement event type
 * @param rssi Signal strength
 * @param mfr_id Manufacturer ID (0x004C for Apple, etc.)
 * @param device_name Device name (can be empty)
 * @param hash Fingerprint hash (8 bytes, or NULL)
 * @param appearance GAP appearance value (device type indicator)
 * @param svc_uuids_16 Array of 16-bit service UUIDs
 * @param svc_uuids_16_count Number of 16-bit service UUIDs
 * @param mfr_data Raw manufacturer data
 * @param mfr_data_len Length of manufacturer data
 */
void ble_log_event(
    const uint8_t addr[6],
    uint8_t addr_type,
    uint8_t event_type,
    int8_t rssi,
    uint16_t mfr_id,
    const char *device_name,
    const uint8_t *hash,
    uint16_t appearance,
    const uint16_t *svc_uuids_16,
    uint8_t svc_uuids_16_count,
    const uint8_t *mfr_data,
    uint8_t mfr_data_len
);

/**
 * Dump log file to serial console.
 */
void ble_log_dump(void);

/**
 * Get log file statistics.
 *
 * @param size_out Current log file size in bytes
 * @param entries_out Approximate number of entries (if tracked)
 */
void ble_log_stats(size_t *size_out, uint32_t *entries_out);

/**
 * Clear the log file.
 */
void ble_log_clear(void);

/**
 * Check if logging is enabled and file is open.
 */
bool ble_log_is_enabled(void);

/**
 * Temporarily pause/resume logging (for performance during heavy activity).
 */
void ble_log_pause(void);
void ble_log_resume(void);

/**
 * Flush any buffered data to disk.
 */
void ble_log_flush(void);

/**
 * Close log file (for shutdown).
 */
void ble_log_close(void);
