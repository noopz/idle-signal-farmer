/**
 * Screen Common Utilities
 *
 * Shared utility functions and state variables used across multiple screen
 * implementation files. This file contains functions extracted from screens.c
 * during the refactoring process.
 */

#include "screen_common.h"
#include "lvgl.h"
#include <stdio.h>
#include <inttypes.h>

/* Shared state variables */

/**
 * Animation callback for opacity changes
 */
void anim_opa_cb(void *obj, int32_t opa)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)opa, 0);
}

/**
 * Get rarity color as hex value
 */
uint32_t get_rarity_color_hex(uint8_t rarity)
{
    switch (rarity) {
        case 1: return 0x888888;  // Common - Gray
        case 2: return 0x4CAF50;  // Uncommon - Green
        case 3: return 0x2196F3;  // Rare - Blue
        case 4: return 0x9C27B0;  // Epic - Purple
        case 5: return 0xFF9800;  // Legendary - Orange
        default: return 0xFFFFFF; // White
    }
}

/**
 * Get rarity name as string
 */
const char *get_rarity_name(uint8_t rarity)
{
    switch (rarity) {
        case 1: return "COMMON";
        case 2: return "UNCOMMON";
        case 3: return "RARE";
        case 4: return "EPIC";
        case 5: return "LEGENDARY";
        default: return "UNKNOWN";
    }
}

/**
 * Format a number with K/M/B suffix for display
 */
void sf_format_number(char *buf, size_t bufsize, uint64_t value)
{
    if (value >= 1000000000ULL) {
        snprintf(buf, bufsize, "%.1fB", value / 1000000000.0);
    } else if (value >= 1000000ULL) {
        snprintf(buf, bufsize, "%.1fM", value / 1000000.0);
    } else if (value >= 1000ULL) {
        snprintf(buf, bufsize, "%.1fK", value / 1000.0);
    } else {
        snprintf(buf, bufsize, "%" PRIu64, value);
    }
}

/**
 * Format a resource value with symbol prefix (e.g., "⟳ 1.2K")
 */
void sf_format_resource(char *buf, size_t bufsize, const char *symbol, uint64_t value)
{
    char num_buf[16];
    sf_format_number(num_buf, sizeof(num_buf), value);
    snprintf(buf, bufsize, "%s %s", symbol, num_buf);
}
