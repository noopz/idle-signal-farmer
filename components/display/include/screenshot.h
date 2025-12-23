/**
 * Screenshot Utility Header
 */

#pragma once

#include "esp_err.h"

/**
 * Capture screenshot and output as binary PPM over serial
 * Fast but may have issues with some terminal emulators
 */
esp_err_t screenshot_capture(void);

/**
 * Capture screenshot and output as hex-encoded RGB565 over serial
 * Slower but safer - works with any terminal
 */
esp_err_t screenshot_capture_hex(void);
