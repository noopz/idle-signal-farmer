/**
 * Catch Queue Component
 *
 * Manages a FIFO queue of newly discovered creatures for UI display.
 * Used to show "catch cards" when multiple new devices are found.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "fingerprint.h"

#define CATCH_QUEUE_SIZE 64

/**
 * Catch queue structure
 * Circular buffer implementation with FIFO behavior
 */
typedef struct {
    device_fingerprint_t entries[CATCH_QUEUE_SIZE];
    uint8_t head;       // Next to show (read position)
    uint8_t tail;       // Next write position
    uint8_t count;      // How many pending
} catch_queue_t;

/**
 * Initialize the catch queue system
 */
esp_err_t catch_queue_init(void);

/**
 * Push a new fingerprint to the queue
 * Returns ESP_OK if added, ESP_ERR_NO_MEM if queue is full
 */
esp_err_t catch_queue_push(const device_fingerprint_t *fp);

/**
 * Peek at the current card without removing it
 * Returns NULL if queue is empty
 */
const device_fingerprint_t* catch_queue_peek(void);

/**
 * Remove the current card and advance to next
 * Returns ESP_OK if successful, ESP_ERR_NOT_FOUND if queue is empty
 */
esp_err_t catch_queue_pop(void);

/**
 * Clear all entries from the queue (skip all)
 */
void catch_queue_clear(void);

/**
 * Get number of pending entries
 */
uint8_t catch_queue_count(void);

/**
 * Check if queue is empty
 */
bool catch_queue_is_empty(void);

/**
 * Check if queue is full
 */
bool catch_queue_is_full(void);
