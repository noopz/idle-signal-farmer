/**
 * BLE Log Implementation
 *
 * Logs BLE scan events to file for offline analysis.
 * Simple implementation: single file, 2MB max, stops when full.
 */

#include "ble_log.h"
#include "sdcard.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "ble_log";

// State
static FILE *s_log_file = NULL;
static char s_log_path[64] = {0};
static size_t s_current_size = 0;
static uint32_t s_entry_count = 0;
static volatile bool s_paused = false;
static volatile bool s_full = false;  // volatile: checked frequently from BLE callback
static SemaphoreHandle_t s_mutex = NULL;

// Write buffer for batching
#define WRITE_BUFFER_SIZE 4096
static char s_write_buffer[WRITE_BUFFER_SIZE];
static size_t s_buffer_pos = 0;

/**
 * Flush buffer to file
 */
static void flush_buffer(void)
{
    if (s_log_file && s_buffer_pos > 0) {
        size_t written = fwrite(s_write_buffer, 1, s_buffer_pos, s_log_file);
        s_current_size += written;
        s_buffer_pos = 0;
    }
}

esp_err_t ble_log_init(void)
{
    ESP_LOGI(TAG, "ble_log_init: checking storage...");
    if (!storage_is_available()) {
        ESP_LOGW(TAG, "Storage not available, BLE logging disabled");
        return ESP_ERR_NOT_FOUND;
    }

    // Create mutex
    ESP_LOGI(TAG, "ble_log_init: creating mutex...");
    s_mutex = xSemaphoreCreateMutex();
    if (!s_mutex) {
        ESP_LOGE(TAG, "Failed to create mutex");
        return ESP_ERR_NO_MEM;
    }

    // Build path
    const char *base = storage_get_path();
    snprintf(s_log_path, sizeof(s_log_path), "%s%s", base, BLE_LOG_FILE);

    // Delete any existing log file first (faster than truncating on SPIFFS)
    ESP_LOGI(TAG, "ble_log_init: removing old log...");
    remove(s_log_path);

    // Open log file (write mode - clear on each boot for fresh data)
    ESP_LOGI(TAG, "ble_log_init: opening %s...", s_log_path);
    s_log_file = fopen(s_log_path, "w");
    if (!s_log_file) {
        ESP_LOGE(TAG, "Failed to open log file: %s", s_log_path);
        return ESP_FAIL;
    }

    // Reset state for fresh session
    s_current_size = 0;
    s_entry_count = 0;
    s_buffer_pos = 0;
    s_full = false;

    // Write session header
    fprintf(s_log_file, "\n# === New session started at %lld ms ===\n",
            esp_timer_get_time() / 1000);
    fprintf(s_log_file, "# Format: timestamp_ms,addr,addr_type,event_type,rssi,mfr_id,name,hash,appearance,svc_uuids,mfr_hex\n");
    fflush(s_log_file);

    ESP_LOGI(TAG, "BLE logging initialized: %s (max %uMB)", s_log_path, BLE_LOG_MAX_SIZE / (1024*1024));
    return ESP_OK;
}

void ble_log_event(
    const uint8_t addr[6],
    uint8_t addr_type,
    uint8_t event_type,
    int8_t rssi,
    uint16_t mfr_id,
    const char *device_name,
    const uint8_t *hash,
    uint16_t appearance,
    const uint16_t *svc_uuids_16,
    uint8_t svc_uuids_16_count,
    const uint8_t *mfr_data,
    uint8_t mfr_data_len)
{
    if (!s_log_file || s_paused || s_full) {
        return;
    }

    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return; // Skip if can't get mutex quickly
    }

    // Check if we're full
    if (s_current_size >= BLE_LOG_MAX_SIZE) {
        s_full = true;
        // Close file to free resources
        flush_buffer();
        fclose(s_log_file);
        s_log_file = NULL;
        ESP_LOGW(TAG, "Log full (%u bytes). Logging stopped. Use 'logclear' to reset.",
                 (unsigned)s_current_size);
        xSemaphoreGive(s_mutex);
        return;
    }

    // Build log entry
    char entry[640];
    int pos = 0;

    // Timestamp (ms since boot)
    int64_t now_ms = esp_timer_get_time() / 1000;
    pos += snprintf(entry + pos, sizeof(entry) - pos, "%lld,", now_ms);

    // MAC address
    pos += snprintf(entry + pos, sizeof(entry) - pos,
                    "%02X:%02X:%02X:%02X:%02X:%02X,",
                    addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);

    // Address type, event type, RSSI
    pos += snprintf(entry + pos, sizeof(entry) - pos, "%u,%u,%d,",
                    addr_type, event_type, rssi);

    // Manufacturer ID
    pos += snprintf(entry + pos, sizeof(entry) - pos, "0x%04X,", mfr_id);

    // Device name (escape commas)
    if (device_name && device_name[0]) {
        char safe_name[33];
        strncpy(safe_name, device_name, 32);
        safe_name[32] = '\0';
        for (int i = 0; safe_name[i]; i++) {
            if (safe_name[i] == ',') safe_name[i] = ';';
            if (safe_name[i] == '\n') safe_name[i] = ' ';
        }
        pos += snprintf(entry + pos, sizeof(entry) - pos, "%s,", safe_name);
    } else {
        pos += snprintf(entry + pos, sizeof(entry) - pos, ",");
    }

    // Hash (if provided)
    if (hash) {
        for (int i = 0; i < 8; i++) {
            pos += snprintf(entry + pos, sizeof(entry) - pos, "%02X", hash[i]);
        }
    }
    pos += snprintf(entry + pos, sizeof(entry) - pos, ",");

    // Appearance (GAP device type)
    if (appearance != 0) {
        pos += snprintf(entry + pos, sizeof(entry) - pos, "0x%04X", appearance);
    }
    pos += snprintf(entry + pos, sizeof(entry) - pos, ",");

    // Service UUIDs (16-bit) - space separated hex values
    if (svc_uuids_16 && svc_uuids_16_count > 0) {
        for (int i = 0; i < svc_uuids_16_count && i < 8; i++) {
            if (i > 0) {
                pos += snprintf(entry + pos, sizeof(entry) - pos, " ");
            }
            pos += snprintf(entry + pos, sizeof(entry) - pos, "%04X", svc_uuids_16[i]);
        }
    }
    pos += snprintf(entry + pos, sizeof(entry) - pos, ",");

    // Manufacturer data hex
    if (mfr_data && mfr_data_len > 0) {
        int max_len = (mfr_data_len > 64) ? 64 : mfr_data_len;
        for (int i = 0; i < max_len; i++) {
            pos += snprintf(entry + pos, sizeof(entry) - pos, "%02X", mfr_data[i]);
        }
    }

    pos += snprintf(entry + pos, sizeof(entry) - pos, "\n");

    // Add to buffer
    if (s_buffer_pos + pos > WRITE_BUFFER_SIZE) {
        flush_buffer();
    }

    if (pos < WRITE_BUFFER_SIZE) {
        memcpy(s_write_buffer + s_buffer_pos, entry, pos);
        s_buffer_pos += pos;
    }

    s_entry_count++;

    // Flush periodically (every 100 entries)
    if (s_entry_count % 100 == 0) {
        flush_buffer();
        fflush(s_log_file);
    }

    xSemaphoreGive(s_mutex);
}

void ble_log_dump(void)
{
    if (!s_log_file) {
        printf("BLE logging not initialized\n");
        return;
    }

    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        printf("Failed to acquire log mutex\n");
        return;
    }

    // Flush any pending data
    flush_buffer();
    fflush(s_log_file);

    xSemaphoreGive(s_mutex);

    // Read and print the log file
    FILE *f = fopen(s_log_path, "r");
    if (!f) {
        printf("Failed to open log file for reading\n");
        return;
    }

    printf("\n========== BLE SCAN LOG START ==========\n");

    char line[256];
    uint32_t line_count = 0;
    while (fgets(line, sizeof(line), f)) {
        printf("%s", line);
        line_count++;

        // Yield every 50 lines to prevent watchdog
        if (line_count % 50 == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }

    fclose(f);

    printf("========== BLE SCAN LOG END (%u lines) ==========\n\n", (unsigned)line_count);
}

void ble_log_stats(size_t *size_out, uint32_t *entries_out)
{
    if (size_out) {
        *size_out = s_current_size + s_buffer_pos;
    }
    if (entries_out) {
        *entries_out = s_entry_count;
    }
}

void ble_log_clear(void)
{
    if (!s_mutex) {
        return;
    }

    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        return;
    }

    // Close existing file if open
    if (s_log_file) {
        fclose(s_log_file);
        s_log_file = NULL;
    }

    // Reopen and truncate
    s_log_file = fopen(s_log_path, "w");
    if (s_log_file) {
        fprintf(s_log_file, "# BLE Scan Log - Cleared at %lld ms\n", esp_timer_get_time() / 1000);
        fprintf(s_log_file, "# Format: timestamp_ms,addr,addr_type,event_type,rssi,mfr_id,name,hash,appearance,svc_uuids,mfr_hex\n");
        fflush(s_log_file);
    }

    s_current_size = 0;
    s_entry_count = 0;
    s_buffer_pos = 0;
    s_full = false;

    xSemaphoreGive(s_mutex);

    ESP_LOGI(TAG, "Log cleared");
}

bool ble_log_is_enabled(void)
{
    return s_log_file != NULL && !s_paused && !s_full;
}

void ble_log_pause(void)
{
    s_paused = true;
}

void ble_log_resume(void)
{
    s_paused = false;
}

void ble_log_flush(void)
{
    if (!s_log_file) {
        return;
    }

    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return;
    }

    flush_buffer();
    fflush(s_log_file);

    xSemaphoreGive(s_mutex);
}

void ble_log_close(void)
{
    if (!s_log_file) {
        return;
    }

    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        return;
    }

    flush_buffer();
    fclose(s_log_file);
    s_log_file = NULL;

    xSemaphoreGive(s_mutex);

    ESP_LOGI(TAG, "Log closed");
}
