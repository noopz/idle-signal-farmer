/**
 * Display Component
 *
 * Handles ST7789 LCD and CST328 touch controller via LVGL.
 */

#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "screens.h"

/**
 * Initialize display hardware and LVGL
 */
esp_err_t display_init(void);

/**
 * Show splash screen with logo
 */
void display_show_splash(void);

/**
 * Show main collection screen
 */
void display_show_collection(void);

/**
 * Show creature detail screen
 */
void display_show_creature_detail(const uint8_t hash[8]);

/**
 * Show "creature caught" animation
 */
void display_show_catch_animation(const char *name, uint8_t rarity);

/**
 * Show statistics screen
 */
void display_show_stats(void);

/**
 * Show Signal Farmer main screen
 */
void display_show_sf_main(void);

/**
 * Update display (call in main loop)
 */
void display_update(void);

/**
 * Check catch queue and show overlay if needed (call in main loop)
 */
void display_check_catch_queue(void);

/**
 * Update Signal Farmer UI (call when state changes)
 */
void display_sf_update(void);

/**
 * Get display width/height
 */
uint16_t display_get_width(void);
uint16_t display_get_height(void);

/**
 * Capture screenshot and output to serial
 */
esp_err_t display_screenshot(void);
