/**
 * Signal Farmer UI - Main Game Screen
 *
 * Cyberpunk-themed idle game UI for BLE device farming.
 * Displays scanning animation, resource counters, recent catches,
 * and navigation to sub-screens.
 *
 * NOTE: This screen is now managed by the navigation system (nav.c).
 * Use nav_goto(SCREEN_SF_MAIN, NULL) to show this screen.
 * The screen is created on-demand and automatically cleaned up on navigation.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "sf_types.h"

/**
 * Update resource counters and scan progress
 * Call this periodically from main loop
 */
void sf_ui_update(void);

/**
 * Add an entry to the recent catch feed with animation
 *
 * @param device_name Name of the caught device
 * @param reward Reward information including rarity and cycles
 */
void sf_ui_add_catch(const char *device_name, const sf_reward_t *reward);

/**
 * Toggle scanning animation on/off
 *
 * @param scanning true to show scanning animation, false to stop
 */
void sf_ui_set_scanning(bool scanning);

/**
 * Update the cycles per second display
 *
 * @param cps Cycles per second value
 */
void sf_ui_set_cps(float cps);
