/**
 * Screen Common Utilities
 *
 * Shared utility functions and state variables used across multiple screen
 * implementation files. This file contains functions extracted from screens.c
 * during the refactoring process.
 */

#include "screen_common.h"
#include "lvgl.h"

/* Shared state variables */
uint8_t s_selected_creature_hash[8] = {0};
lv_obj_t *s_list_content = NULL;
creature_sort_t s_current_sort_mode = SORT_RECENT;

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
