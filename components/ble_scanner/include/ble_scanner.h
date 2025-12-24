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
    uint8_t event_type;           // Advertisement type (BLE_HCI_ADV_RPT_EVTYPE_*): ADV_IND, NONCONN_IND, SCAN_RSP, etc.
                                  // Used for beacon filtering (NONCONN_IND), scan response merging, and connectable device detection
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
    uint32_t filtered_beacons;
    uint32_t mutex_failures;
    uint32_t pending_timeouts;          // SCAN_RSP never arrived
    uint32_t pending_evictions;         // Buffer overflow, oldest entry evicted
    uint32_t orphaned_scan_responses;   // SCAN_RSP arrived before ADV_IND
    uint32_t scan_duration_sec;
} ble_scan_stats_t;

void ble_scanner_get_stats(ble_scan_stats_t *stats);

/**
 * Process pending scan results from ring buffer.
 * Call this from the main loop to handle BLE events in main task context.
 * This does the heavy processing (fingerprinting, storage) outside the BLE callback.
 *
 * @param max_to_process Maximum number of events to process per call (0 = all)
 * @return Number of events processed
 */
uint32_t ble_scanner_process_pending(uint32_t max_to_process);
