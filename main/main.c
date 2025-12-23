/**
 * BLE Pokemon Collector
 *
 * A handheld device that passively scans for Bluetooth devices,
 * fingerprints them, and "collects" them like Pokemon.
 *
 * Hardware: Waveshare ESP32-S3-Touch-LCD-2.8
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "driver/uart.h"

#include "ble_scanner.h"
#include "fingerprint.h"
#include "creature_storage.h"
#include "catch_queue.h"
#include "display.h"
#include "audio.h"
#include "sdcard.h"

static const char *TAG = "ble_pokemon";

// Serial command buffer
static char s_cmd_buf[32];
static int s_cmd_idx = 0;

/**
 * Check for serial commands (non-blocking)
 */
static void check_serial_commands(void)
{
    int c;
    while ((c = getchar()) != EOF) {
        if (c == '\n' || c == '\r') {
            if (s_cmd_idx > 0) {
                s_cmd_buf[s_cmd_idx] = '\0';

                // Process command
                if (strcmp(s_cmd_buf, "ss") == 0 || strcmp(s_cmd_buf, "screenshot") == 0) {
                    display_screenshot();
                } else if (strcmp(s_cmd_buf, "help") == 0) {
                    printf("\nCommands:\n");
                    printf("  ss, screenshot - Capture screenshot\n");
                    printf("  help           - Show this help\n\n");
                }

                s_cmd_idx = 0;
            }
        } else if (s_cmd_idx < (int)sizeof(s_cmd_buf) - 1) {
            s_cmd_buf[s_cmd_idx++] = c;
        }
    }
}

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

    // Initialize subsystems (AUDIO DISABLED - causes crash, needs investigation)

    // DISABLED - crashes device: ESP_LOGI(TAG, "Initializing audio...");
    // DISABLED - crashes device: audio_init();

    ESP_LOGI(TAG, "Initializing display...");
    display_init();

    ESP_LOGI(TAG, "Initializing creature storage...");
    creature_storage_init();

    ESP_LOGI(TAG, "Initializing catch queue...");
    catch_queue_init();

    ESP_LOGI(TAG, "Initializing fingerprint engine...");
    fingerprint_init();

    // DISABLED - causes watchdog crash when combined with list screen
    // TODO: Investigate BLE + list screen interaction
    // ESP_LOGI(TAG, "Initializing BLE scanner...");
    // ble_scanner_init();

    // DISABLED - audio crashes: audio_play_startup();

    // Splash screen is already shown by nav_init() during display_init()
    // Wait 2 seconds while updating LVGL for animations
    for (int i = 0; i < 125; i++) {  // 125 * 16ms = 2 seconds
        display_update();
        vTaskDelay(pdMS_TO_TICKS(16));
    }

    // Switch to main collection screen
    display_show_collection();

    ESP_LOGI(TAG, "Ready! Scanning for creatures... (Audio disabled)");

    ESP_LOGI(TAG, "Serial commands: 'ss' for screenshot, 'help' for list");

    // Main loop - process events
    while (1) {
        display_update();
        display_check_catch_queue();
        check_serial_commands();
        vTaskDelay(pdMS_TO_TICKS(16)); // ~60fps
    }
}
