/**
 * Signal Farmer Stats UI
 *
 * Debug/stats screen showing current game mechanics state.
 * Use nav_goto(SCREEN_SF_STATS, NULL) to show this screen.
 */

#pragma once

#include "lvgl.h"

/**
 * Create the stats screen
 * @return The created screen object
 */
lv_obj_t *sf_stats_ui_create(void);

/**
 * Destroy and clean up stats screen
 */
void sf_stats_ui_destroy(void);

/**
 * Refresh stats display with current values
 */
void sf_stats_ui_refresh(void);
