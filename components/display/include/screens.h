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
    SCREEN_SF_MAIN,
    SCREEN_SF_UPGRADES,
    SCREEN_SF_TIERS,
    SCREEN_SF_STATS,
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
 * Get current screen type
 */
screen_type_t nav_get_current_screen(void);

