/**
 * BLE Scanner Component
 *
 * Passive BLE scanning with extended advertising support (BLE 5.0).
 * Extracts all advertising data for fingerprinting.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

/**
 * Raw scan result from a BLE device
 */
typedef struct {
    uint8_t addr[6];              // MAC address (may be randomized)
    uint8_t addr_type;            // Public, random, etc.
    int8_t rssi;                  // Signal strength
    uint8_t adv_data[255];        // Raw advertising data (BLE 5.0: up to 255 bytes)
    uint8_t adv_data_len;
    uint8_t scan_rsp_data[255];   // Scan response data
    uint8_t scan_rsp_len;
    int64_t timestamp_us;         // Microseconds since boot
} ble_scan_result_t;

/**
 * Callback invoked when a device is discovered
 */
typedef void (*ble_scan_callback_t)(const ble_scan_result_t *result);

/**
 * Initialize the BLE scanner
 */
esp_err_t ble_scanner_init(void);

/**
 * Start passive scanning
 */
esp_err_t ble_scanner_start(void);

/**
 * Stop scanning
 */
esp_err_t ble_scanner_stop(void);

/**
 * Register callback for scan results
 */
void ble_scanner_register_callback(ble_scan_callback_t callback);

/**
 * Get scan statistics
 */
typedef struct {
    uint32_t total_advertisements;
    uint32_t unique_devices;
    uint32_t scan_duration_sec;
} ble_scan_stats_t;

void ble_scanner_get_stats(ble_scan_stats_t *stats);
