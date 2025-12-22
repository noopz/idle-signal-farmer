/**
 * Storage Component
 *
 * Smart storage system that:
 * 1. Uses SD card if available
 * 2. Falls back to internal SPIFFS if no SD card
 * 3. Migrates data from SPIFFS to SD when SD becomes available
 */

#pragma once

#include <stdbool.h>
#include "esp_err.h"

/**
 * Storage type currently in use
 */
typedef enum {
    STORAGE_NONE,       // No storage available
    STORAGE_SPIFFS,     // Using internal flash
    STORAGE_SDCARD      // Using SD card
} storage_type_t;

/**
 * Initialize storage system
 * Tries SD card first, falls back to SPIFFS
 * Returns ESP_OK if any storage is available
 */
esp_err_t storage_init(void);

/**
 * Get current storage type
 */
storage_type_t storage_get_type(void);

/**
 * Check if storage is available
 */
bool storage_is_available(void);

/**
 * Get the base path for creature storage
 * Returns "/sdcard" or "/spiffs" depending on active storage
 */
const char* storage_get_path(void);

/**
 * Get full path to creatures.json file
 */
const char* storage_get_creatures_path(void);

/**
 * Check for SD card insertion and migrate if needed
 * Call this periodically (e.g., every few seconds)
 * Returns true if migration occurred
 */
bool storage_check_and_migrate(void);

/**
 * Force a check for SD card (useful after user inserts card)
 */
esp_err_t storage_try_mount_sdcard(void);

/**
 * Unmount storage (for shutdown)
 */
esp_err_t storage_unmount(void);

// Legacy compatibility
#define sdcard_init()           storage_init()
#define sdcard_is_mounted()     (storage_get_type() == STORAGE_SDCARD)
#define sdcard_get_mount_point() storage_get_path()
