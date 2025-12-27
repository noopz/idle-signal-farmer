/**
 * Screen Common Internal Header
 *
 * Shared declarations for screen implementation files.
 * This is an internal header used during the refactoring of screens.c
 * into multiple smaller files.
 */

#ifndef SCREEN_COMMON_H
#define SCREEN_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include "lvgl.h"
#include "sf_types.h"

// =============================================================================
// SHARED COLOR SCHEME
// =============================================================================
#define SF_COLOR_BG         0x0a0e14  // Deep black background
#define SF_COLOR_PRIMARY    0x00ff41  // Matrix green
#define SF_COLOR_SECONDARY  0x00d4ff  // Cyan (cycles)
#define SF_COLOR_GHOSTS     0xff00ff  // Magenta (ghosts)
#define SF_COLOR_UI_CHROME  0x1a1a2e  // Dark blue-gray (UI panels)
#define SF_COLOR_COMMON     0xaaaaaa  // Gray (muted text)
#define SF_COLOR_LOCKED     0x444444  // Dark gray (locked items)
#define SF_COLOR_AVAILABLE  0x00d4ff  // Cyan (available)
#define SF_COLOR_OWNED      0x00ff41  // Green (owned)
#define SF_COLOR_MAXED      0xffd700  // Gold (maxed)

// =============================================================================
// SHARED LAYOUT CONSTANTS
// =============================================================================
#define SF_HEADER_HEIGHT    50  // Standard header height (two-line)

// =============================================================================
// SHARED HELPER FUNCTIONS
// =============================================================================

/**
 * Format a number with K/M/B suffix for display
 * @param buf Output buffer
 * @param bufsize Size of output buffer
 * @param value Value to format
 */
void sf_format_number(char *buf, size_t bufsize, uint64_t value);

/**
 * Format a resource value with symbol prefix (e.g., "⟳ 1.2K")
 * @param buf Output buffer
 * @param bufsize Size of output buffer
 * @param symbol LVGL symbol string (e.g., LV_SYMBOL_REFRESH)
 * @param value Value to format
 */
void sf_format_resource(char *buf, size_t bufsize, const char *symbol, uint64_t value);

// =============================================================================
// FORWARD DECLARATIONS FOR SCREEN CREATORS
// =============================================================================

/* Forward declarations for screen creators */
lv_obj_t *create_splash_screen(void *data);
lv_obj_t *create_sf_main_screen(void *data);
lv_obj_t *create_sf_upgrades_screen(void *data);
lv_obj_t *create_sf_tiers_screen(void *data);
lv_obj_t *create_sf_stats_screen(void *data);

/* Shared utility function declarations */
uint32_t get_rarity_color_hex(uint8_t rarity);
const char *get_rarity_name(uint8_t rarity);
void anim_opa_cb(void *obj, int32_t opa);

#endif // SCREEN_COMMON_H
