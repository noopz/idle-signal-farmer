/**
 * BLE Scanner Implementation
 *
 * Uses NimBLE for BLE 5.0 extended advertising support.
 *
 * Architecture: Ring buffer + main loop processing
 * - BLE callback just pushes raw events to ring buffer (~10µs)
 * - Main loop calls ble_scanner_process_pending() to do heavy processing
 * - This prevents blocking the NimBLE host task
 */

#include "ble_scanner.h"
#include "fingerprint.h"

#include <stdint.h>
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

static const char *TAG = "ble_scanner";

static ble_scan_callback_t s_callback = NULL;
static ble_scan_stats_t s_stats = {0};
static int64_t s_scan_start_time = 0;

//=============================================================================
// Ring Buffer for Raw Scan Events
//=============================================================================

// Raw event - minimal data copied in callback
typedef struct {
    uint8_t addr[6];
    uint8_t addr_type;
    uint8_t event_type;
    int8_t rssi;
    uint8_t data[255];
    uint8_t data_len;
    int64_t timestamp_us;
} raw_scan_event_t;

#define RING_BUFFER_SIZE 32  // Increased from 16 - prevents data loss in crowded RF environments

static raw_scan_event_t s_ring_buffer[RING_BUFFER_SIZE];
static volatile uint32_t s_ring_head = 0;  // Write position (BLE callback)
static volatile uint32_t s_ring_tail = 0;  // Read position (main loop)
static uint32_t s_ring_overflow = 0;

// Lock-free single-producer single-consumer ring buffer
static inline bool ring_buffer_push(const raw_scan_event_t *event)
{
    uint32_t next_head = (s_ring_head + 1) % RING_BUFFER_SIZE;

    if (next_head == s_ring_tail) {
        // Buffer full
        s_ring_overflow++;
        return false;
    }

    memcpy(&s_ring_buffer[s_ring_head], event, sizeof(raw_scan_event_t));
    s_ring_head = next_head;
    return true;
}

static inline bool ring_buffer_pop(raw_scan_event_t *event)
{
    if (s_ring_head == s_ring_tail) {
        // Buffer empty
        return false;
    }

    memcpy(event, &s_ring_buffer[s_ring_tail], sizeof(raw_scan_event_t));
    s_ring_tail = (s_ring_tail + 1) % RING_BUFFER_SIZE;
    return true;
}

//=============================================================================
// Scan Response Merging (called from main loop, not BLE callback)
//=============================================================================

typedef struct {
    uint8_t addr[6];
    uint8_t addr_type;
    uint8_t event_type;
    int8_t rssi;
    uint8_t adv_data[255];
    uint8_t adv_data_len;
    int64_t timestamp_us;
    bool pending;
} pending_scan_t;

#define MAX_PENDING_SCANS 8  // Small buffer - scan responses arrive quickly
#define PENDING_TIMEOUT_US 500000  // 500ms timeout

static pending_scan_t s_pending_scans[MAX_PENDING_SCANS] = {0};

static pending_scan_t* find_pending(const uint8_t *addr, uint8_t addr_type, pending_scan_t *buffer)
{
    for (int i = 0; i < MAX_PENDING_SCANS; i++) {
        if (buffer[i].pending &&
            memcmp(buffer[i].addr, addr, 6) == 0 &&
            buffer[i].addr_type == addr_type) {
            return &buffer[i];
        }
    }
    return NULL;
}

static pending_scan_t* find_free_slot(pending_scan_t *buffer)
{
    int64_t now = esp_timer_get_time();
    pending_scan_t *oldest = NULL;
    int64_t oldest_time = INT64_MAX;

    for (int i = 0; i < MAX_PENDING_SCANS; i++) {
        if (!buffer[i].pending) {
            return &buffer[i];
        }

        // Check for timeout
        if (now - buffer[i].timestamp_us > PENDING_TIMEOUT_US) {
            buffer[i].pending = false;
            s_stats.pending_timeouts++;
            return &buffer[i];
        }

        // Track oldest for LRU eviction
        if (buffer[i].timestamp_us < oldest_time) {
            oldest_time = buffer[i].timestamp_us;
            oldest = &buffer[i];
        }
    }

    // Evict oldest
    if (oldest) {
        oldest->pending = false;
        s_stats.pending_evictions++;
        return oldest;
    }

    return NULL;
}

// Process a single raw event - called from main loop
static void process_raw_event(const raw_scan_event_t *raw)
{
    uint8_t event_type = raw->event_type;

    // Non-connectable beacons (NONCONN_IND, SCAN_IND) - process directly
    // These are constant ambient signals that earn cycles in Signal Farmer
    if (event_type == BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND ||
        event_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND) {
        s_stats.filtered_beacons++;  // Track beacon count

        // Process beacon directly (no SCAN_RSP to wait for)
        ble_scan_result_t result = {0};
        memcpy(result.addr, raw->addr, 6);
        result.addr_type = raw->addr_type;
        result.rssi = raw->rssi;
        result.event_type = event_type;
        result.timestamp_us = raw->timestamp_us;
        memcpy(result.adv_data, raw->data, raw->data_len);
        result.adv_data_len = raw->data_len;

        fingerprint_process_scan(&result);

        if (s_callback) {
            s_callback(&result);
        }
        return;
    }

    if (event_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP) {
        // SCAN_RSP - find pending ADV_IND and merge
        pending_scan_t *pending = find_pending(raw->addr, raw->addr_type, s_pending_scans);

        if (pending) {
            // Found matching ADV_IND, merge and process
            ble_scan_result_t result = {0};

            memcpy(result.addr, pending->addr, 6);
            result.addr_type = pending->addr_type;
            result.rssi = raw->rssi;  // Use SCAN_RSP RSSI (more recent)
            result.event_type = pending->event_type;
            result.timestamp_us = pending->timestamp_us;

            // Copy ADV data from pending
            memcpy(result.adv_data, pending->adv_data, pending->adv_data_len);
            result.adv_data_len = pending->adv_data_len;

            // Copy SCAN_RSP data from current event
            memcpy(result.scan_rsp_data, raw->data, raw->data_len);
            result.scan_rsp_len = raw->data_len;

            pending->pending = false;

            // Now do the heavy processing (in main loop context!)
            fingerprint_process_scan(&result);

            if (s_callback) {
                s_callback(&result);
            }
        } else {
            // Orphaned SCAN_RSP (arrived before ADV_IND) - skip it, device will be seen again
            s_stats.orphaned_scan_responses++;
        }
    } else if (event_type == BLE_HCI_ADV_RPT_EVTYPE_ADV_IND) {
        // ADV_IND only - connectable devices, store as pending, wait for SCAN_RSP
        pending_scan_t *pending = find_free_slot(s_pending_scans);
        if (pending) {
            memcpy(pending->addr, raw->addr, 6);
            pending->addr_type = raw->addr_type;
            pending->event_type = event_type;
            pending->rssi = raw->rssi;
            pending->timestamp_us = raw->timestamp_us;
            memcpy(pending->adv_data, raw->data, raw->data_len);
            pending->adv_data_len = raw->data_len;
            pending->pending = true;
        }
    }
    // Other event types are ignored
}

//=============================================================================
// Public API: Process Pending (called from main loop)
//=============================================================================

uint32_t ble_scanner_process_pending(uint32_t max_to_process)
{
    raw_scan_event_t raw;
    uint32_t processed = 0;
    static uint32_t s_total_processed = 0;

    // Process events from ring buffer
    while (ring_buffer_pop(&raw)) {
        process_raw_event(&raw);
        processed++;
        s_total_processed++;

        // Log every 100 events
        if (s_total_processed % 100 == 0) {
            ESP_LOGI(TAG, "Processed %lu events total, overflow=%lu",
                     (unsigned long)s_total_processed, (unsigned long)s_ring_overflow);
        }

        if (max_to_process > 0 && processed >= max_to_process) {
            break;
        }
    }

    // Also check for timed-out pending scans
    int64_t now = esp_timer_get_time();
    for (int i = 0; i < MAX_PENDING_SCANS; i++) {
        if (s_pending_scans[i].pending &&
            (now - s_pending_scans[i].timestamp_us) > PENDING_TIMEOUT_US) {
            // Process timed-out ADV without SCAN_RSP
            pending_scan_t *p = &s_pending_scans[i];

            ble_scan_result_t result = {0};
            memcpy(result.addr, p->addr, 6);
            result.addr_type = p->addr_type;
            result.event_type = p->event_type;
            result.rssi = p->rssi;
            result.timestamp_us = p->timestamp_us;
            memcpy(result.adv_data, p->adv_data, p->adv_data_len);
            result.adv_data_len = p->adv_data_len;
            result.scan_rsp_len = 0;  // No scan response

            p->pending = false;
            s_stats.pending_timeouts++;

            fingerprint_process_scan(&result);

            if (s_callback) {
                s_callback(&result);
            }
        }
    }

    return processed;
}

//=============================================================================
// BLE Callback - MINIMAL WORK, just push to ring buffer
//=============================================================================

static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
        case BLE_GAP_EVENT_DISC: {
            s_stats.total_advertisements++;

            // Track beacon count but don't filter - Signal Farmer needs them for CPS
            if (event->disc.event_type == BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND ||
                event->disc.event_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND) {
                s_stats.filtered_beacons++;  // Rename: now just a counter, not filtered
            }

            // Just copy to ring buffer - NO heavy processing here!
            raw_scan_event_t raw = {0};
            memcpy(raw.addr, event->disc.addr.val, 6);
            raw.addr_type = event->disc.addr.type;
            raw.event_type = event->disc.event_type;
            raw.rssi = event->disc.rssi;
            raw.timestamp_us = esp_timer_get_time();

            if (event->disc.length_data > 0 && event->disc.length_data <= 255) {
                memcpy(raw.data, event->disc.data, event->disc.length_data);
                raw.data_len = event->disc.length_data;
            }

            ring_buffer_push(&raw);
            break;
        }

        case BLE_GAP_EVENT_EXT_DISC: {
            s_stats.total_advertisements++;

            // Track beacon count but don't filter - Signal Farmer needs them for CPS
            if (event->ext_disc.legacy_event_type == BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND ||
                event->ext_disc.legacy_event_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND) {
                s_stats.filtered_beacons++;  // Rename: now just a counter, not filtered
            }

            // Just copy to ring buffer - NO heavy processing here!
            raw_scan_event_t raw = {0};
            memcpy(raw.addr, event->ext_disc.addr.val, 6);
            raw.addr_type = event->ext_disc.addr.type;
            raw.event_type = event->ext_disc.legacy_event_type;
            raw.rssi = event->ext_disc.rssi;
            raw.timestamp_us = esp_timer_get_time();

            if (event->ext_disc.length_data > 0 && event->ext_disc.length_data <= 255) {
                memcpy(raw.data, event->ext_disc.data, event->ext_disc.length_data);
                raw.data_len = event->ext_disc.length_data;
            }

            ring_buffer_push(&raw);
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

//=============================================================================
// BLE Host Task and Initialization
//=============================================================================

static void ble_host_task(void *param)
{
    ESP_LOGI(TAG, "BLE host task started");
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void on_sync(void)
{
    ESP_LOGI(TAG, "BLE stack synchronized");
    ble_scanner_start();
}

static void on_reset(int reason)
{
    ESP_LOGW(TAG, "BLE stack reset, reason: %d", reason);
}

esp_err_t ble_scanner_init(void)
{
    ESP_LOGI(TAG, "Initializing BLE scanner (ring buffer architecture)...");

    // Clear ring buffer
    s_ring_head = 0;
    s_ring_tail = 0;
    s_ring_overflow = 0;

    // Clear pending buffers
    memset(s_pending_scans, 0, sizeof(s_pending_scans));

    // Clear stats
    memset(&s_stats, 0, sizeof(s_stats));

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

    // Configure scan parameters - active scanning for device names
    // 20% duty cycle to leave room for other tasks
    ext_params.passive = 0;           // Active scanning for SCAN_RSP
    ext_params.itvl = 160;            // 100ms interval (0.625ms units)
    ext_params.window = 32;           // 20ms window (20% duty cycle)

    disc_params.passive = 0;          // Active scanning
    disc_params.itvl = 160;           // 100ms interval
    disc_params.window = 32;          // 20ms window
    disc_params.filter_duplicates = 1; // Filter at controller level

    // Try extended scanning first (BLE 5.0)
    ESP_LOGI(TAG, "Starting extended scan (BLE 5.0)...");
    rc = ble_gap_ext_disc(0, 0, 0, 0, BLE_HCI_SCAN_FILT_NO_WL, 0,
                          &ext_params, NULL, gap_event_handler, NULL);

    if (rc != 0) {
        ESP_LOGW(TAG, "Extended scan failed (%d), using legacy scan", rc);
        rc = ble_gap_disc(0, BLE_HS_FOREVER, &disc_params, gap_event_handler, NULL);
    }

    if (rc != 0) {
        ESP_LOGE(TAG, "Failed to start scan: %d", rc);
        return ESP_FAIL;
    }

    s_scan_start_time = esp_timer_get_time();
    ESP_LOGI(TAG, "Scanning started (active, 20%% duty cycle, dup filter ON)");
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
        stats->filtered_beacons = s_stats.filtered_beacons;
        stats->mutex_failures = s_ring_overflow;  // Repurpose: ring buffer overflows
        stats->pending_timeouts = s_stats.pending_timeouts;
        stats->pending_evictions = s_stats.pending_evictions;
        stats->orphaned_scan_responses = s_stats.orphaned_scan_responses;
        stats->scan_duration_sec = (esp_timer_get_time() - s_scan_start_time) / 1000000;
    }
}
