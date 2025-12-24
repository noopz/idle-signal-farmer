/**
 * Signal Farmer Upgrades UI Screen
 *
 * Purchase screen for Signal Farmer upgrades with category tabs.
 * Displays available upgrades, costs, and current bonuses.
 *
 * NOTE: This screen is now managed by the navigation system (nav.c).
 * Use nav_goto(SCREEN_SF_UPGRADES, NULL) to show this screen.
 * The screen is created on-demand and automatically cleaned up on navigation.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

/**
 * Refresh upgrade list and stats
 * Call this after purchases or resource changes
 */
void sf_upgrades_ui_refresh(void);
