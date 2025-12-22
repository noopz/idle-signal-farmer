/**
 * Device Fingerprinting Component
 *
 * Extracts identifying features from BLE advertising data to create
 * a stable fingerprint even when MAC addresses are randomized.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "ble_scanner.h"

/**
 * Fingerprint features extracted from advertising data
 */
typedef struct {
    // MAC-based features
    uint8_t oui[3];               // First 3 bytes of MAC (often preserved even in random MACs)
    bool is_random_addr;          // Whether MAC appears randomized

    // Advertising data features
    char device_name[32];         // Complete or shortened local name
    uint16_t appearance;          // GAP appearance value
    int8_t tx_power;              // Transmit power level (if advertised)

    // Manufacturer data
    uint16_t manufacturer_id;     // Company identifier
    uint8_t manufacturer_data[64];
    uint8_t manufacturer_data_len;

    // Service UUIDs
    uint16_t service_uuids_16[16];  // 16-bit service UUIDs
    uint8_t service_uuids_16_count;
    uint8_t service_uuids_128[4][16];  // 128-bit service UUIDs
    uint8_t service_uuids_128_count;

    // Timing characteristics
    uint16_t adv_interval_ms;     // Advertising interval (if detectable)

    // Signal characteristics
    int8_t rssi_avg;              // Average RSSI (for proximity estimation)
} fingerprint_features_t;

/**
 * Final computed fingerprint
 */
typedef struct device_fingerprint_t {
    uint8_t hash[8];              // 64-bit fingerprint hash (the "species ID")
    uint8_t confidence;           // 0-100, how unique this fingerprint is
    fingerprint_features_t features;  // Raw features used to compute hash
} device_fingerprint_t;

/**
 * Initialize fingerprint engine
 */
esp_err_t fingerprint_init(void);

/**
 * Process a scan result and extract fingerprint
 * Returns true if this is a new/interesting device
 */
bool fingerprint_process_scan(const ble_scan_result_t *scan);

/**
 * Get the fingerprint for a recently scanned device
 */
const device_fingerprint_t* fingerprint_get_last(void);

/**
 * Compute fingerprint hash from features
 */
void fingerprint_compute_hash(const fingerprint_features_t *features, uint8_t hash_out[8]);

/**
 * Get human-readable device type from fingerprint
 */
const char* fingerprint_get_device_type(const device_fingerprint_t *fp);

/**
 * Estimate manufacturer from fingerprint
 */
const char* fingerprint_get_manufacturer(const device_fingerprint_t *fp);
