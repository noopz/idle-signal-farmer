/**
 * Catch Queue Implementation
 *
 * Thread-safe FIFO queue for managing newly discovered creatures.
 */

#include "catch_queue.h"
#include "fingerprint.h"

#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "catch_queue";

// Static queue instance
static catch_queue_t s_queue = {0};

// Mutex for thread-safe access (BLE scanner runs in separate task)
static SemaphoreHandle_t s_mutex = NULL;

esp_err_t catch_queue_init(void)
{
    ESP_LOGI(TAG, "Initializing catch queue...");

    // Initialize queue
    memset(&s_queue, 0, sizeof(catch_queue_t));
    s_queue.head = 0;
    s_queue.tail = 0;
    s_queue.count = 0;

    // Create mutex for thread safety
    s_mutex = xSemaphoreCreateMutex();
    if (!s_mutex) {
        ESP_LOGE(TAG, "Failed to create mutex");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "Catch queue initialized (size: %d)", CATCH_QUEUE_SIZE);
    return ESP_OK;
}

esp_err_t catch_queue_push(const device_fingerprint_t *fp)
{
    if (!fp) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!s_mutex) {
        ESP_LOGE(TAG, "Queue not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    // Acquire mutex
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGW(TAG, "Failed to acquire mutex for push");
        return ESP_ERR_TIMEOUT;
    }

    // If queue is full, drop oldest to make room (prevents UI lockup)
    if (s_queue.count >= CATCH_QUEUE_SIZE) {
        ESP_LOGW(TAG, "Catch queue full, dropping oldest entry");
        s_queue.head = (s_queue.head + 1) % CATCH_QUEUE_SIZE;
        s_queue.count--;
    }

    // Add to queue at tail position
    memcpy(&s_queue.entries[s_queue.tail], fp, sizeof(device_fingerprint_t));

    // Advance tail with wraparound
    s_queue.tail = (s_queue.tail + 1) % CATCH_QUEUE_SIZE;
    s_queue.count++;

    ESP_LOGI(TAG, "Added to catch queue (count: %d)", s_queue.count);

    // Release mutex
    xSemaphoreGive(s_mutex);
    return ESP_OK;
}

const device_fingerprint_t* catch_queue_peek(void)
{
    if (!s_mutex) {
        ESP_LOGE(TAG, "Queue not initialized");
        return NULL;
    }

    // Acquire mutex
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGW(TAG, "Failed to acquire mutex for peek");
        return NULL;
    }

    const device_fingerprint_t *result = NULL;

    // Check if queue is empty
    if (s_queue.count > 0) {
        result = &s_queue.entries[s_queue.head];
    }

    // Release mutex
    xSemaphoreGive(s_mutex);
    return result;
}

esp_err_t catch_queue_pop(void)
{
    if (!s_mutex) {
        ESP_LOGE(TAG, "Queue not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    // Acquire mutex
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGW(TAG, "Failed to acquire mutex for pop");
        return ESP_ERR_TIMEOUT;
    }

    // Check if queue is empty
    if (s_queue.count == 0) {
        xSemaphoreGive(s_mutex);
        return ESP_ERR_NOT_FOUND;
    }

    // Advance head with wraparound
    s_queue.head = (s_queue.head + 1) % CATCH_QUEUE_SIZE;
    s_queue.count--;

    ESP_LOGI(TAG, "Popped from catch queue (remaining: %d)", s_queue.count);

    // Release mutex
    xSemaphoreGive(s_mutex);
    return ESP_OK;
}

void catch_queue_clear(void)
{
    if (!s_mutex) {
        ESP_LOGE(TAG, "Queue not initialized");
        return;
    }

    // Acquire mutex
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGW(TAG, "Failed to acquire mutex for clear");
        return;
    }

    // Reset queue to empty state
    s_queue.head = 0;
    s_queue.tail = 0;
    s_queue.count = 0;

    ESP_LOGI(TAG, "Catch queue cleared");

    // Release mutex
    xSemaphoreGive(s_mutex);
}

uint8_t catch_queue_count(void)
{
    if (!s_mutex) {
        ESP_LOGE(TAG, "Queue not initialized");
        return 0;
    }

    // Acquire mutex
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGW(TAG, "Failed to acquire mutex for count");
        return 0;
    }

    uint8_t count = s_queue.count;

    // Release mutex
    xSemaphoreGive(s_mutex);
    return count;
}

bool catch_queue_is_empty(void)
{
    return catch_queue_count() == 0;
}

bool catch_queue_is_full(void)
{
    return catch_queue_count() >= CATCH_QUEUE_SIZE;
}
