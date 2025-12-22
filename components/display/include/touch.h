/**
 * Touch Input Driver for CST328
 *
 * Handles touch input via I2C and registers with LVGL as an input device.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

/**
 * Initialize touch input driver and register with LVGL
 *
 * @return ESP_OK on success
 */
esp_err_t touch_driver_init(void);

/**
 * Read touch data from CST328 controller
 *
 * @param x Pointer to store X coordinate
 * @param y Pointer to store Y coordinate
 * @return true if touch detected, false otherwise
 */
bool touch_read(uint16_t *x, uint16_t *y);
