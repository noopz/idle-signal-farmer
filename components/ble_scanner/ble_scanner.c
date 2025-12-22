/**
 * BLE Scanner Implementation
 *
 * Uses NimBLE for BLE 5.0 extended advertising support.
 */

#include "ble_scanner.h"
#include "fingerprint.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"

static const char *TAG = "ble_scanner";

static ble_scan_callback_t s_callback = NULL;
static ble_scan_stats_t s_stats = {0};
static int64_t s_scan_start_time = 0;

// GAP event handler for scan results
static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
        case BLE_GAP_EVENT_DISC: {
            // Standard advertising packet
            ble_scan_result_t result = {0};

            memcpy(result.addr, event->disc.addr.val, 6);
            result.addr_type = event->disc.addr.type;
            result.rssi = event->disc.rssi;
            result.timestamp_us = esp_timer_get_time();

            // Copy advertising data (length_data is uint8_t, always <= 255)
            if (event->disc.length_data > 0) {
                memcpy(result.adv_data, event->disc.data, event->disc.length_data);
                result.adv_data_len = event->disc.length_data;
            }

            s_stats.total_advertisements++;

            // Process through fingerprinting
            fingerprint_process_scan(&result);

            // Call user callback if registered
            if (s_callback) {
                s_callback(&result);
            }
            break;
        }

        case BLE_GAP_EVENT_EXT_DISC: {
            // Extended advertising (BLE 5.0) - up to 255 bytes
            ble_scan_result_t result = {0};

            memcpy(result.addr, event->ext_disc.addr.val, 6);
            result.addr_type = event->ext_disc.addr.type;
            result.rssi = event->ext_disc.rssi;
            result.timestamp_us = esp_timer_get_time();

            // Copy extended advertising data (length_data is uint8_t, always <= 255)
            if (event->ext_disc.length_data > 0) {
                memcpy(result.adv_data, event->ext_disc.data, event->ext_disc.length_data);
                result.adv_data_len = event->ext_disc.length_data;
            }

            s_stats.total_advertisements++;

            // Process through fingerprinting
            fingerprint_process_scan(&result);

            if (s_callback) {
                s_callback(&result);
            }
            break;
        }

        case BLE_GAP_EVENT_DISC_COMPLETE:
            ESP_LOGI(TAG, "Scan complete, restarting...");
            ble_scanner_start();
            break;

        default:
            break;
    }

    return 0;
}

static void ble_host_task(void *param)
{
    ESP_LOGI(TAG, "BLE host task started");
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void on_sync(void)
{
    ESP_LOGI(TAG, "BLE stack synchronized");
    // Start scanning automatically when stack is ready
    ble_scanner_start();
}

static void on_reset(int reason)
{
    ESP_LOGW(TAG, "BLE stack reset, reason: %d", reason);
}

esp_err_t ble_scanner_init(void)
{
    ESP_LOGI(TAG, "Initializing BLE scanner...");

    // Initialize NimBLE
    esp_err_t ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init NimBLE: %s", esp_err_to_name(ret));
        return ret;
    }

    // Configure callbacks
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;

    // Start the host task
    nimble_port_freertos_init(ble_host_task);

    ESP_LOGI(TAG, "BLE scanner initialized");
    return ESP_OK;
}

esp_err_t ble_scanner_start(void)
{
    struct ble_gap_ext_disc_params ext_params = {0};
    struct ble_gap_disc_params disc_params = {0};
    int rc;

    // Configure extended scan parameters (BLE 5.0)
    ext_params.passive = 1;           // Passive scanning - don't send scan requests
    ext_params.itvl = 160;            // 100ms interval (units of 0.625ms)
    ext_params.window = 80;           // 50ms window

    disc_params.passive = 1;
    disc_params.itvl = 160;
    disc_params.window = 80;
    disc_params.filter_duplicates = 0;  // Don't filter - we want all advertisements

    // Try extended scanning first (BLE 5.0)
    rc = ble_gap_ext_disc(0, 0, 0, 0, BLE_HCI_SCAN_FILT_NO_WL, 0,
                          &ext_params, NULL, gap_event_handler, NULL);

    if (rc != 0) {
        // Fall back to legacy scanning
        ESP_LOGW(TAG, "Extended scan failed (%d), using legacy scan", rc);
        rc = ble_gap_disc(0, BLE_HS_FOREVER, &disc_params, gap_event_handler, NULL);
    }

    if (rc != 0) {
        ESP_LOGE(TAG, "Failed to start scan: %d", rc);
        return ESP_FAIL;
    }

    s_scan_start_time = esp_timer_get_time();
    ESP_LOGI(TAG, "Scanning started (passive, BLE 5.0 extended)");
    return ESP_OK;
}

esp_err_t ble_scanner_stop(void)
{
    int rc = ble_gap_disc_cancel();
    if (rc != 0 && rc != BLE_HS_EALREADY) {
        ESP_LOGE(TAG, "Failed to stop scan: %d", rc);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Scanning stopped");
    return ESP_OK;
}

void ble_scanner_register_callback(ble_scan_callback_t callback)
{
    s_callback = callback;
}

void ble_scanner_get_stats(ble_scan_stats_t *stats)
{
    if (stats) {
        stats->total_advertisements = s_stats.total_advertisements;
        stats->unique_devices = s_stats.unique_devices;
        stats->scan_duration_sec = (esp_timer_get_time() - s_scan_start_time) / 1000000;
    }
}
