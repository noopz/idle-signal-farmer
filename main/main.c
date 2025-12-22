/**
 * BLE Pokemon Collector
 *
 * A handheld device that passively scans for Bluetooth devices,
 * fingerprints them, and "collects" them like Pokemon.
 *
 * Hardware: Waveshare ESP32-S3-Touch-LCD-2.8
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "ble_scanner.h"
#include "fingerprint.h"
#include "creature_storage.h"
#include "catch_queue.h"
#include "display.h"
#include "audio.h"
#include "sdcard.h"

static const char *TAG = "ble_pokemon";

void app_main(void)
{
    ESP_LOGI(TAG, "=== BLE Pokemon Collector ===");
    ESP_LOGI(TAG, "Initializing...");

    // Initialize NVS (required for BLE)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize storage (tries SD card first, falls back to internal flash)
    ESP_LOGI(TAG, "Initializing storage...");
    ret = storage_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Storage initialization failed: %s", esp_err_to_name(ret));
        ESP_LOGW(TAG, "Collection will not be saved!");
    } else {
        ESP_LOGI(TAG, "Storage: %s",
                 storage_get_type() == STORAGE_SDCARD ? "SD card" : "internal flash (SPIFFS)");
    }

    // Initialize subsystems
    ESP_LOGI(TAG, "Initializing audio...");
    audio_init();

    ESP_LOGI(TAG, "Initializing display...");
    display_init();

    ESP_LOGI(TAG, "Initializing creature storage...");
    creature_storage_init();

    ESP_LOGI(TAG, "Initializing catch queue...");
    catch_queue_init();

    ESP_LOGI(TAG, "Initializing fingerprint engine...");
    fingerprint_init();

    ESP_LOGI(TAG, "Initializing BLE scanner...");
    ble_scanner_init();

    // Play startup sound
    audio_play_startup();

    // Show splash screen
    display_show_splash();
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Start scanning
    ESP_LOGI(TAG, "Starting BLE scan...");
    ble_scanner_start();

    // Show main collection screen
    display_show_collection();

    ESP_LOGI(TAG, "Ready! Scanning for creatures...");

    // Main loop - process events
    uint32_t loop_count = 0;
    while (1) {
        display_update();
        display_check_catch_queue();  // Check if there are creatures to display

        // Check for SD card insertion every ~5 seconds (300 loops at ~60fps)
        loop_count++;
        if (loop_count >= 300) {
            loop_count = 0;
            if (storage_check_and_migrate()) {
                ESP_LOGI(TAG, "Migrated to SD card storage!");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(16)); // ~60fps
    }
}
