/**
 * Signal Farmer Tiers UI - Location Selection Screen
 */

#pragma once

#include "lvgl.h"

/**
 * Create the tiers selection screen
 */
lv_obj_t *create_sf_tiers_screen(void *data);

/**
 * Refresh the tiers UI (after unlock or switch)
 */
void sf_tiers_ui_refresh(void);
