/**
 * Creature Storage Component
 *
 * Manages the collection of discovered BLE "creatures" (device fingerprints).
 * Stores data on SD card with NVS fallback.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

// Forward declaration
typedef struct device_fingerprint_t device_fingerprint_t;

/**
 * Stored creature record
 */
typedef struct {
    uint8_t hash[8];              // Fingerprint hash (unique ID)
    char name[32];                // Device name or generated name
    char type[24];                // Device type (Phone, Watch, etc.)
    char manufacturer[24];        // Manufacturer name
    uint16_t appearance;          // BLE appearance value
    uint16_t manufacturer_id;     // Company ID
    int64_t first_seen;           // Timestamp when first captured (us since boot)
    int64_t last_seen;            // Timestamp when last seen
    int8_t rssi_best;             // Best RSSI seen
    uint16_t sightings;           // How many times seen
    uint8_t confidence;           // Fingerprint confidence 0-100
    uint8_t rarity;               // Calculated rarity 1-5
} creature_record_t;

/**
 * Collection statistics
 */
typedef struct {
    uint32_t total_creatures;     // Total unique creatures collected
    uint32_t total_sightings;     // Total number of sightings
    uint32_t rarity_counts[5];    // Creatures per rarity level
    int64_t session_start;        // When this session started
    uint32_t session_start_count; // How many creatures existed when session started
    uint32_t session_new_creatures; // New creatures caught this session
} collection_stats_t;

/**
 * Initialize creature storage (SD card + NVS)
 */
esp_err_t creature_storage_init(void);

/**
 * Add a new creature from fingerprint
 * Returns ESP_OK if new, ESP_ERR_ALREADY_EXISTS if already collected
 */
esp_err_t creature_storage_add(const device_fingerprint_t *fp);

/**
 * Check if creature with this hash exists
 */
bool creature_storage_exists(const uint8_t hash[8]);

/**
 * Get a creature record by hash
 */
esp_err_t creature_storage_get(const uint8_t hash[8], creature_record_t *record);

/**
 * Get the index (ID) of a creature by its hash
 * Returns the 1-based index in order of capture, or 0 if not found
 */
uint32_t creature_storage_get_index(const uint8_t hash[8]);

/**
 * Update sighting count for existing creature
 */
esp_err_t creature_storage_update_sighting(const uint8_t hash[8], int8_t rssi);

/**
 * Get total collection count
 */
uint32_t creature_storage_count(void);

/**
 * Get collection statistics
 */
void creature_storage_get_stats(collection_stats_t *stats);

/**
 * Iterate through collection
 * Callback returns true to continue, false to stop
 */
typedef bool (*creature_iterator_t)(const creature_record_t *record, void *ctx);
void creature_storage_iterate(creature_iterator_t callback, void *ctx);

/**
 * Get creatures sorted by various criteria
 */
typedef enum {
    SORT_RECENT,        // Most recently caught
    SORT_RARITY,        // Rarest first
    SORT_SIGHTINGS,     // Most seen first
    SORT_NAME           // Alphabetical
} creature_sort_t;

/**
 * Get a page of creatures for display
 * Returns number of creatures copied
 */
uint32_t creature_storage_get_page(creature_record_t *records, uint32_t max_count,
                                   uint32_t offset, creature_sort_t sort);

/**
 * Save collection to SD card
 */
esp_err_t creature_storage_save(void);

/**
 * Load collection from SD card
 */
esp_err_t creature_storage_load(void);

/**
 * Clear all creatures from storage
 * Erases in-memory data and deletes saved file
 */
esp_err_t creature_storage_clear(void);

/**
 * Check if there are pending saves
 * Used by main loop to defer saves away from BLE processing
 */
bool creature_storage_needs_save(void);

/**
 * Perform deferred save if needed
 * Call from main loop when memory pressure is lower
 */
esp_err_t creature_storage_do_deferred_save(void);
