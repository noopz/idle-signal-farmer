/**
 * Signal Farmer
 *
 * An idle game that passively scans for Bluetooth devices,
 * fingerprints them, and rewards the player with resources.
 *
 * Hardware: Waveshare ESP32-S3-Touch-LCD-2.8
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "driver/uart.h"

#include "ble_scanner.h"
#include "fingerprint.h"
#include "display.h"
#include "audio.h"
#include "sdcard.h"
#include "ble_log.h"
#include "sf_state.h"
#include "sf_mechanics.h"
#include "sf_ui.h"
#include "screens.h"
#include "esp_timer.h"

static const char *TAG = "main";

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
                } else if (strcmp(s_cmd_buf, "clear") == 0 || strcmp(s_cmd_buf, "reset") == 0) {
                    printf("Clearing Signal Farmer state...\n");
                    sf_state_reset();
                    printf("Done! Restart device or refresh UI.\n");
                } else if (strcmp(s_cmd_buf, "stats") == 0) {
                    ble_scan_stats_t stats;
                    ble_scanner_get_stats(&stats);
                    printf("\n=== BLE Scan Stats ===\n");
                    printf("Total advertisements: %lu\n", (unsigned long)stats.total_advertisements);
                    printf("Unique devices:       %lu\n", (unsigned long)stats.unique_devices);
                    printf("Filtered beacons:     %lu\n", (unsigned long)stats.filtered_beacons);
                    printf("Pending timeouts:     %lu\n", (unsigned long)stats.pending_timeouts);
                    printf("Pending evictions:    %lu\n", (unsigned long)stats.pending_evictions);
                    printf("Orphaned SCAN_RSP:    %lu\n", (unsigned long)stats.orphaned_scan_responses);
                    printf("Mutex failures:       %lu\n", (unsigned long)stats.mutex_failures);
                    printf("Scan duration:        %lu sec\n\n", (unsigned long)stats.scan_duration_sec);
                } else if (strcmp(s_cmd_buf, "log") == 0 || strcmp(s_cmd_buf, "dump") == 0) {
                    ble_log_dump();
                } else if (strcmp(s_cmd_buf, "logclear") == 0) {
                    printf("Clearing BLE log...\n");
                    ble_log_clear();
                    printf("Done!\n");
                } else if (strcmp(s_cmd_buf, "logstats") == 0) {
                    size_t log_size;
                    uint32_t log_entries;
                    ble_log_stats(&log_size, &log_entries);
                    printf("\n=== BLE Log Stats ===\n");
                    printf("File size:  %u bytes\n", (unsigned)log_size);
                    printf("Entries:    %lu\n", (unsigned long)log_entries);
                    printf("Enabled:    %s\n\n", ble_log_is_enabled() ? "yes" : "no");
                } else if (strncmp(s_cmd_buf, "sf_cycles ", 10) == 0) {
                    // Add cycles for testing
                    uint64_t amount = strtoull(s_cmd_buf + 10, NULL, 10);
                    sf_resources_t add = {.cycles = amount, .ghosts = 0, .exploits = 0, .cred = 0};
                    sf_state_add_resources(&add);
                    sf_state_save();
                    printf("Added %llu cycles\n", (unsigned long long)amount);
                    if (nav_get_current_screen() == SCREEN_SF_MAIN) {
                        display_sf_update();
                    }
                } else if (strncmp(s_cmd_buf, "sf_ghosts ", 10) == 0) {
                    // Add ghosts for testing
                    uint32_t amount = strtoul(s_cmd_buf + 10, NULL, 10);
                    sf_resources_t add = {.cycles = 0, .ghosts = amount, .exploits = 0, .cred = 0};
                    sf_state_add_resources(&add);
                    sf_state_save();
                    printf("Added %lu ghosts\n", (unsigned long)amount);
                    if (nav_get_current_screen() == SCREEN_SF_MAIN) {
                        display_sf_update();
                    }
                } else if (strncmp(s_cmd_buf, "sf_tier ", 8) == 0) {
                    // Unlock and switch to a tier directly
                    uint8_t tier = (uint8_t)strtoul(s_cmd_buf + 8, NULL, 10);
                    if (tier >= SF_MAX_TIERS) {
                        printf("Invalid tier %d (max: %d)\n", tier, SF_MAX_TIERS - 1);
                    } else {
                        sf_state_unlock_tier(tier);
                        sf_state_set_current_tier(tier);
                        sf_state_save();
                        printf("Unlocked and switched to tier %d\n", tier);
                        if (nav_get_current_screen() == SCREEN_SF_MAIN) {
                            display_sf_update();
                        }
                    }
                } else if (strcmp(s_cmd_buf, "sf_reset") == 0) {
                    // Reset Signal Farmer progression
                    printf("Resetting Signal Farmer progression...\n");
                    sf_state_reset();
                    printf("Done! UI will refresh automatically.\n");
                    if (nav_get_current_screen() == SCREEN_SF_MAIN) {
                        display_sf_update();
                    }
                } else if (strcmp(s_cmd_buf, "help") == 0) {
                    printf("\nCommands:\n");
                    printf("  ss, screenshot - Capture screenshot\n");
                    printf("  clear, reset   - Clear all creatures\n");
                    printf("  stats          - Show BLE scan statistics\n");
                    printf("  log, dump      - Dump BLE scan log to console\n");
                    printf("  logclear       - Clear BLE scan log\n");
                    printf("  logstats       - Show BLE log file stats\n");
                    printf("\nSignal Farmer Debug:\n");
                    printf("  sf_cycles <n>  - Add cycles\n");
                    printf("  sf_ghosts <n>  - Add ghosts\n");
                    printf("  sf_tier <n>    - Unlock and switch to tier\n");
                    printf("  sf_reset       - Reset progression\n");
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
    ESP_LOGI(TAG, "=== Signal Farmer ===");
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

    // Initialize BLE logging (for field data collection)
    ESP_LOGI(TAG, "Initializing BLE logging...");
    ret = ble_log_init();
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "BLE logging enabled");
    } else {
        ESP_LOGW(TAG, "BLE logging disabled (no storage)");
    }

    // Initialize subsystems (AUDIO DISABLED - causes crash, needs investigation)

    // DISABLED - crashes device: ESP_LOGI(TAG, "Initializing audio...");
    // DISABLED - crashes device: audio_init();

    ESP_LOGI(TAG, "Initializing display...");
    display_init();

    // DEBUG: Clear Signal Farmer state before init
    ESP_LOGW(TAG, "DEBUG: Clearing Signal Farmer NVS on startup");
    {
        nvs_handle_t nvs_handle;
        if (nvs_open("signal_farm", NVS_READWRITE, &nvs_handle) == ESP_OK) {
            nvs_erase_all(nvs_handle);
            nvs_commit(nvs_handle);
            nvs_close(nvs_handle);
        }
    }

    // Initialize Signal Farmer state
    ESP_LOGI(TAG, "Initializing Signal Farmer state...");
    ret = sf_state_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Signal Farmer state initialization failed: %s", esp_err_to_name(ret));
    }

    // Initialize Signal Farmer game mechanics
    ESP_LOGI(TAG, "Initializing Signal Farmer mechanics...");
    sf_mechanics_init();

    // DEBUG: Clear BLE log on startup
    ESP_LOGW(TAG, "DEBUG: Clearing BLE log on startup");
    ble_log_clear();

    ESP_LOGI(TAG, "Initializing fingerprint engine...");
    fingerprint_init();

    // DISABLED - audio crashes: audio_play_startup();

    // Splash screen is already shown by nav_init() during display_init()
    // Wait 2 seconds while updating LVGL for animations
    for (int i = 0; i < 125; i++) {  // 125 * 16ms = 2 seconds
        display_update();
        vTaskDelay(pdMS_TO_TICKS(16));
    }

    // Switch to Signal Farmer main screen (uses proper LVGL locking)
    display_show_sf_main();

    // CRITICAL: Force render of SF UI BEFORE starting BLE
    // The complex SF UI must be fully rendered before BLE activates
    // to avoid SPI DMA conflicts during the heavy initial draw
    for (int i = 0; i < 10; i++) {  // ~160ms to fully render
        display_update();
        vTaskDelay(pdMS_TO_TICKS(16));
    }

    // Initialize BLE AFTER display is fully settled
    // BLE PHY init conflicts with SPI DMA if done during display setup
    ESP_LOGI(TAG, "Initializing BLE scanner...");
    ble_scanner_init();

    // Update UI to show scanning is active
    sf_ui_set_scanning(true);

    ESP_LOGI(TAG, "Ready! Scanning for BLE devices...");

    ESP_LOGI(TAG, "Serial commands: 'ss' for screenshot, 'help' for list");

    ESP_LOGI(TAG, "=== Entering main loop ===");

    // Main loop - process events
    uint32_t loop_count = 0;
    uint32_t autosave_count = 0;
    const uint32_t AUTOSAVE_INTERVAL_MS = 60000;  // 60 seconds
    const uint32_t LOOP_DELAY_MS = 16;
    const uint32_t AUTOSAVE_LOOPS = AUTOSAVE_INTERVAL_MS / LOOP_DELAY_MS;  // ~3750 loops
    static int64_t last_sf_check = 0;

    while (1) {
        display_update();

        // Throttled Signal Farmer UI update (every 500ms)
        // Always update when on SF_MAIN to keep CPS/resources fresh
        int64_t now = esp_timer_get_time();
        if (now - last_sf_check > 500000) {  // 500ms
            if (nav_get_current_screen() == SCREEN_SF_MAIN) {
                display_sf_update();  // Uses proper LVGL locking
                sf_state_clear_dirty();
            } else if (sf_state_is_dirty()) {
                sf_state_clear_dirty();  // Clear dirty flag even if not on screen
            }
            last_sf_check = now;
        }

        // Process BLE scan results from ring buffer (heavy processing here, not in BLE callback)
        // Process up to 5 per iteration to keep UI responsive
        uint32_t processed = ble_scanner_process_pending(5);

        check_serial_commands();

        // Auto-save Signal Farmer state every 60 seconds (non-blocking)
        autosave_count++;
        if (autosave_count >= AUTOSAVE_LOOPS) {
            autosave_count = 0;
            esp_err_t save_ret = sf_state_save();
            if (save_ret != ESP_OK) {
                ESP_LOGW(TAG, "Signal Farmer auto-save failed: %s", esp_err_to_name(save_ret));
            }
        }

        // Debug: print stats every ~5 seconds (312 iterations at 16ms each)
        loop_count++;
        if (loop_count >= 312) {
            loop_count = 0;
            ble_scan_stats_t stats;
            ble_scanner_get_stats(&stats);
            ESP_LOGI(TAG, "BLE: %lu adv, %lu unique, %lu beacons, %lu processed this cycle",
                     (unsigned long)stats.total_advertisements,
                     (unsigned long)stats.unique_devices,
                     (unsigned long)stats.filtered_beacons,
                     (unsigned long)processed);
        }

        vTaskDelay(pdMS_TO_TICKS(LOOP_DELAY_MS)); // ~60fps
    }
}
