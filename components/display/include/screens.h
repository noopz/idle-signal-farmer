/**
 * Screen Navigation System
 *
 * Implements LVGL-based screen navigation with transition animations
 * and a navigation stack for back button support.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

/**
 * Screen types
 */
typedef enum {
    SCREEN_SPLASH,
    SCREEN_LIST,
    SCREEN_DETAIL,
    SCREEN_STATS,
    SCREEN_SF_MAIN,
    SCREEN_SF_UPGRADES,
} screen_type_t;

/**
 * Initialize the navigation system
 * Must be called after display_init() and LVGL is ready
 */
esp_err_t nav_init(void);

/**
 * Navigate to a specific screen
 * Uses animated transition (fade in by default)
 *
 * @param screen Screen type to navigate to
 * @param data Optional data pointer to pass to screen (e.g., creature hash for detail view)
 */
void nav_goto(screen_type_t screen, void *data);

/**
 * Navigate back to previous screen
 * Returns true if navigation occurred, false if already at root
 */
bool nav_back(void);

/**
 * Show catch overlay on top of current screen (legacy version)
 * This is a modal overlay, not a separate screen
 *
 * @param name Creature name
 * @param rarity Creature rarity (1-5)
 * @deprecated Use nav_check_catch_queue() instead for queue-based display
 */
void nav_show_catch_overlay(const char *name, uint8_t rarity);

/**
 * Check catch queue and show overlay if items are pending
 * This should be called periodically from the main loop
 * Automatically creates overlay with queue integration showing:
 * - Counter (X of Y)
 * - Device info from creature_storage
 * - Rarity stars with color and name
 * - NEXT/SKIP ALL buttons (or DONE on last card)
 */
void nav_check_catch_queue(void);

/**
 * Hide the catch overlay
 */
void nav_hide_catch_overlay(void);

/**
 * Get current screen type
 */
screen_type_t nav_get_current_screen(void);

/**
 * Refresh the list screen with updated creature data
 * Only has effect if currently on the list screen
 */
void nav_refresh_list(void);
