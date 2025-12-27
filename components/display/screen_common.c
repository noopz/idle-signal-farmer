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

// =============================================================================
// SHARED STYLES
// =============================================================================
static bool s_styles_initialized = false;
static lv_style_t s_style_screen_bg;
static lv_style_t s_style_panel;
static lv_style_t s_style_button;
static lv_style_t s_style_label_primary;
static lv_style_t s_style_label_secondary;
static lv_style_t s_style_label_ghosts;
static lv_style_t s_style_label_muted;

void sf_styles_init(void)
{
    if (s_styles_initialized) return;

    // Screen background - deep black
    lv_style_init(&s_style_screen_bg);
    lv_style_set_bg_color(&s_style_screen_bg, lv_color_hex(SF_COLOR_BG));
    lv_style_set_bg_opa(&s_style_screen_bg, LV_OPA_COVER);
    lv_style_set_pad_all(&s_style_screen_bg, 0);

    // Panel style (header, footer, etc)
    lv_style_init(&s_style_panel);
    lv_style_set_bg_color(&s_style_panel, lv_color_hex(SF_COLOR_UI_CHROME));
    lv_style_set_bg_opa(&s_style_panel, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_panel, 0);
    lv_style_set_radius(&s_style_panel, 0);

    // Button style (back button, etc)
    lv_style_init(&s_style_button);
    lv_style_set_bg_color(&s_style_button, lv_color_hex(SF_COLOR_BG));
    lv_style_set_bg_opa(&s_style_button, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_button, 1);
    lv_style_set_border_color(&s_style_button, lv_color_hex(SF_COLOR_PRIMARY));
    lv_style_set_radius(&s_style_button, 2);

    // Label - primary (green)
    lv_style_init(&s_style_label_primary);
    lv_style_set_text_color(&s_style_label_primary, lv_color_hex(SF_COLOR_PRIMARY));
    lv_style_set_text_font(&s_style_label_primary, &lv_font_montserrat_14);

    // Label - secondary (cyan)
    lv_style_init(&s_style_label_secondary);
    lv_style_set_text_color(&s_style_label_secondary, lv_color_hex(SF_COLOR_SECONDARY));
    lv_style_set_text_font(&s_style_label_secondary, &lv_font_montserrat_14);

    // Label - ghosts (magenta)
    lv_style_init(&s_style_label_ghosts);
    lv_style_set_text_color(&s_style_label_ghosts, lv_color_hex(SF_COLOR_GHOSTS));
    lv_style_set_text_font(&s_style_label_ghosts, &lv_font_montserrat_14);

    // Label - muted (gray)
    lv_style_init(&s_style_label_muted);
    lv_style_set_text_color(&s_style_label_muted, lv_color_hex(SF_COLOR_COMMON));
    lv_style_set_text_font(&s_style_label_muted, &lv_font_montserrat_14);

    s_styles_initialized = true;
}

lv_style_t *sf_style_screen_bg(void)    { return &s_style_screen_bg; }
lv_style_t *sf_style_panel(void)        { return &s_style_panel; }
lv_style_t *sf_style_button(void)       { return &s_style_button; }
lv_style_t *sf_style_label_primary(void)   { return &s_style_label_primary; }
lv_style_t *sf_style_label_secondary(void) { return &s_style_label_secondary; }
lv_style_t *sf_style_label_ghosts(void)    { return &s_style_label_ghosts; }
lv_style_t *sf_style_label_muted(void)     { return &s_style_label_muted; }

// =============================================================================
// UTILITY FUNCTIONS
// =============================================================================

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
