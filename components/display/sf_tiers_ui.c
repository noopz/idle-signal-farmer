/**
 * Signal Farmer Tiers UI - Location Selection Screen
 *
 * Shows all 8 tier locations with:
 * - Current tier indicator
 * - Locked/unlocked status
 * - Unlock costs for locked tiers
 * - Tap to switch or unlock
 */

#include "sf_tiers_ui.h"
#include "sf_ui.h"
#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "sf_state.h"
#include "sf_tiers.h"
#include "lvgl.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

static const char *TAG = "sf_tiers_ui";

// =============================================================================
// COLOR SCHEME (matching sf_ui.c)
// =============================================================================
#define COLOR_BG         0x0a0e14  // Deep black background
#define COLOR_PRIMARY    0x00ff41  // Matrix green
#define COLOR_SECONDARY  0x00d4ff  // Cyan (cycles)
#define COLOR_GHOSTS     0xff00ff  // Magenta (ghosts)
#define COLOR_UI_CHROME  0x1a1a2e  // Dark blue-gray (UI panels)
#define COLOR_LOCKED     0x444444  // Dark gray
#define COLOR_UNLOCKED   0x00d4ff  // Cyan
#define COLOR_CURRENT    0x00ff41  // Green
#define COLOR_AFFORDABLE 0xffd700  // Gold

// =============================================================================
// LAYOUT CONSTANTS
// =============================================================================
#define HEADER_HEIGHT    50
#define LIST_HEIGHT      (LCD_HEIGHT - HEADER_HEIGHT)
#define TIER_ITEM_HEIGHT 46

// =============================================================================
// TIER COUNT
// =============================================================================
// We use sf_tier_get_count() to get the actual number of tiers dynamically

// =============================================================================
// STYLES
// =============================================================================
static bool s_styles_initialized = false;
static lv_style_t s_style_screen_bg;
static lv_style_t s_style_panel;
static lv_style_t s_style_button;
static lv_style_t s_style_label_primary;
static lv_style_t s_style_label_muted;

// =============================================================================
// UI STATE
// =============================================================================
static lv_obj_t *s_tier_list = NULL;
static lv_obj_t *s_header_cycles_label = NULL;
static lv_obj_t *s_header_ghosts_label = NULL;

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

static void format_number(char *buf, size_t bufsize, uint64_t value)
{
    if (value >= 1000000000) {
        snprintf(buf, bufsize, "%.1fB", value / 1000000000.0);
    } else if (value >= 1000000) {
        snprintf(buf, bufsize, "%.1fM", value / 1000000.0);
    } else if (value >= 1000) {
        snprintf(buf, bufsize, "%.1fK", value / 1000.0);
    } else {
        snprintf(buf, bufsize, "%" PRIu64, value);
    }
}

// =============================================================================
// STYLE INITIALIZATION
// =============================================================================

static void init_styles(void)
{
    if (s_styles_initialized) return;

    // Screen background
    lv_style_init(&s_style_screen_bg);
    lv_style_set_bg_color(&s_style_screen_bg, lv_color_hex(COLOR_BG));
    lv_style_set_bg_opa(&s_style_screen_bg, LV_OPA_COVER);
    lv_style_set_pad_all(&s_style_screen_bg, 0);

    // Panel
    lv_style_init(&s_style_panel);
    lv_style_set_bg_color(&s_style_panel, lv_color_hex(COLOR_UI_CHROME));
    lv_style_set_bg_opa(&s_style_panel, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_panel, 0);
    lv_style_set_radius(&s_style_panel, 0);

    // Button
    lv_style_init(&s_style_button);
    lv_style_set_bg_color(&s_style_button, lv_color_hex(COLOR_BG));
    lv_style_set_bg_opa(&s_style_button, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_button, 1);
    lv_style_set_border_color(&s_style_button, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_radius(&s_style_button, 2);

    // Labels
    lv_style_init(&s_style_label_primary);
    lv_style_set_text_color(&s_style_label_primary, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_text_font(&s_style_label_primary, &lv_font_montserrat_14);

    lv_style_init(&s_style_label_muted);
    lv_style_set_text_color(&s_style_label_muted, lv_color_hex(COLOR_LOCKED));
    lv_style_set_text_font(&s_style_label_muted, &lv_font_montserrat_14);

    s_styles_initialized = true;
}

// =============================================================================
// SCREEN DELETE CALLBACK
// =============================================================================

static void screen_delete_cb(lv_event_t *e)
{
    (void)e;
    ESP_LOGI(TAG, "Tiers screen deleted");
    s_tier_list = NULL;
    s_header_cycles_label = NULL;
    s_header_ghosts_label = NULL;
}

// =============================================================================
// EVENT CALLBACKS
// =============================================================================

static void back_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Back button clicked");
        nav_back();
    }
}

// Deferred refresh callback - called after LVGL finishes processing current event
static void deferred_refresh_cb(void *data)
{
    (void)data;
    sf_tiers_ui_refresh();
}

static void tier_item_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_CLICKED) return;

    uint8_t tier_id = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    ESP_LOGI(TAG, "Tier %d clicked", tier_id);

    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) return;

    // Check if already current
    if (state->current_tier == tier_id) {
        ESP_LOGI(TAG, "Already on tier %d", tier_id);
        return;
    }

    // Check if unlocked
    if (state->tier_unlocked[tier_id]) {
        // Switch to this tier
        esp_err_t err = sf_state_set_current_tier(tier_id);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Switched to tier %d", tier_id);
            sf_state_save();
            // Defer refresh to avoid rebuilding UI during event processing
            lv_async_call(deferred_refresh_cb, NULL);
        }
    } else {
        // Try to unlock
        if (sf_tier_can_unlock(tier_id)) {
            esp_err_t err = sf_tier_unlock(tier_id);
            if (err == ESP_OK) {
                ESP_LOGI(TAG, "Unlocked tier %d", tier_id);
                // Also switch to it
                sf_state_set_current_tier(tier_id);
                sf_state_save();
                // Defer refresh to avoid rebuilding UI during event processing
                lv_async_call(deferred_refresh_cb, NULL);
            }
        } else {
            ESP_LOGW(TAG, "Cannot unlock tier %d - insufficient resources", tier_id);
        }
    }
}

// =============================================================================
// UI REFRESH
// =============================================================================

static void refresh_tier_list(void)
{
    if (s_tier_list == NULL) return;

    lv_obj_clean(s_tier_list);

    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) return;

    uint8_t current_tier = sf_tier_get_current();
    uint8_t tier_count = sf_tier_get_count();

    // Create tier items
    for (uint8_t i = 0; i < tier_count; i++) {
        const sf_tier_def_t *tier_def = sf_tier_get_def(i);
        if (tier_def == NULL) continue;

        bool is_current = (i == current_tier);
        bool is_unlocked = state->tier_unlocked[i];
        bool can_afford = false;

        // Check if can afford
        if (!is_unlocked) {
            bool has_cycles = (state->resources.cycles >= tier_def->unlock_cost_cycles);
            bool has_ghosts = (state->resources.ghosts >= tier_def->unlock_cost_ghosts);
            can_afford = has_cycles && has_ghosts;
        }

        // Determine color
        uint32_t color;
        const char *icon;
        if (is_current) {
            color = COLOR_CURRENT;
            icon = "*";  // Current
        } else if (is_unlocked) {
            color = COLOR_UNLOCKED;
            icon = "o";  // Unlocked
        } else if (can_afford) {
            color = COLOR_AFFORDABLE;
            icon = "$";  // Can unlock
        } else {
            color = COLOR_LOCKED;
            icon = "x";  // Locked
        }

        // Create item container
        lv_obj_t *item = lv_obj_create(s_tier_list);
        lv_obj_set_size(item, LCD_WIDTH - 16, TIER_ITEM_HEIGHT);
        lv_obj_set_style_bg_color(item, lv_color_hex(COLOR_UI_CHROME), 0);
        lv_obj_set_style_bg_opa(item, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(item, 1, 0);
        lv_obj_set_style_border_color(item, lv_color_hex(color), 0);
        lv_obj_set_style_radius(item, 3, 0);
        lv_obj_set_style_pad_all(item, 2, 0);
        lv_obj_clear_flag(item, LV_OBJ_FLAG_SCROLLABLE);

        // Make all tiers clickable, but allow scroll gestures to bubble up
        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
        lv_obj_add_event_cb(item, tier_item_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)i);

        // Line 1: icon + tier name
        char line1[48];
        snprintf(line1, sizeof(line1), "%s %s", icon, tier_def->name);

        lv_obj_t *label1 = lv_label_create(item);
        lv_label_set_text(label1, line1);
        lv_obj_set_style_text_color(label1, lv_color_hex(color), 0);
        lv_obj_set_style_text_font(label1, &lv_font_montserrat_14, 0);
        lv_obj_align(label1, LV_ALIGN_TOP_LEFT, 4, 2);

        // Line 2: cost (for locked tiers) or status
        char line2[48];
        if (is_current) {
            snprintf(line2, sizeof(line2), "CURRENT");
        } else if (is_unlocked) {
            snprintf(line2, sizeof(line2), "UNLOCKED");
        } else {
            // Show unlock cost
            char cycles_buf[16];
            format_number(cycles_buf, sizeof(cycles_buf), tier_def->unlock_cost_cycles);

            if (tier_def->unlock_cost_ghosts > 0) {
                char ghosts_buf[16];
                format_number(ghosts_buf, sizeof(ghosts_buf), tier_def->unlock_cost_ghosts);
                snprintf(line2, sizeof(line2), "%s" LV_SYMBOL_REFRESH " + %s" LV_SYMBOL_IMAGE,
                         cycles_buf, ghosts_buf);
            } else {
                snprintf(line2, sizeof(line2), "%s" LV_SYMBOL_REFRESH, cycles_buf);
            }
        }

        lv_obj_t *label2 = lv_label_create(item);
        lv_label_set_text(label2, line2);
        lv_obj_set_style_text_font(label2, &lv_font_montserrat_14, 0);
        if (is_current) {
            lv_obj_set_style_text_color(label2, lv_color_hex(COLOR_CURRENT), 0);
        } else if (is_unlocked) {
            lv_obj_set_style_text_color(label2, lv_color_hex(COLOR_UNLOCKED), 0);
        } else if (can_afford) {
            lv_obj_set_style_text_color(label2, lv_color_hex(COLOR_AFFORDABLE), 0);
        } else {
            lv_obj_set_style_text_color(label2, lv_color_hex(0x666666), 0);  // Dimmed
        }
        lv_obj_align(label2, LV_ALIGN_BOTTOM_LEFT, 20, -2);
    }
}

// =============================================================================
// SCREEN CREATION
// =============================================================================

lv_obj_t *create_sf_tiers_screen(void *data)
{
    (void)data;
    ESP_LOGI(TAG, "Creating tiers screen");

    init_styles();

    // Create screen
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &s_style_screen_bg, 0);
    lv_obj_add_event_cb(screen, screen_delete_cb, LV_EVENT_DELETE, NULL);

    // =========================================================================
    // HEADER (50px) - Two rows like main screen
    // Row 1: Back button + title
    // Row 2: Resources (ghosts left, cycles right)
    // =========================================================================
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, LCD_WIDTH, HEADER_HEIGHT);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_add_style(header, &s_style_panel, 0);
    lv_obj_set_style_pad_all(header, 4, 0);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    // Row 1: Back button + title
    // Position button with negative offset to compensate for header padding
    // and extend into corner for easier touch
    lv_obj_t *back_btn = lv_button_create(header);
    lv_obj_set_size(back_btn, 48, 24);
    lv_obj_set_pos(back_btn, -4, -4);  // Extend into padding area
    lv_obj_add_style(back_btn, &s_style_button, 0);
    lv_obj_add_event_cb(back_btn, back_btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_add_style(back_label, &s_style_label_primary, 0);
    lv_obj_center(back_label);

    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "LOCATIONS");
    lv_obj_add_style(title, &s_style_label_primary, 0);
    lv_obj_set_pos(title, 50, 2);

    // Row 2: Resources
    const sf_game_state_t *state = sf_state_get();

    // Ghosts counter (left side, row 2)
    s_header_ghosts_label = lv_label_create(header);
    if (state) {
        char buf[32];
        format_number(buf, sizeof(buf), state->resources.ghosts);
        char text[48];
        snprintf(text, sizeof(text), LV_SYMBOL_IMAGE " %s", buf);
        lv_label_set_text(s_header_ghosts_label, text);
    } else {
        lv_label_set_text(s_header_ghosts_label, LV_SYMBOL_IMAGE " 0");
    }
    lv_obj_set_style_text_color(s_header_ghosts_label, lv_color_hex(COLOR_GHOSTS), 0);
    lv_obj_set_style_text_font(s_header_ghosts_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_header_ghosts_label, 4, 24);

    // Cycles counter (right side, row 2)
    s_header_cycles_label = lv_label_create(header);
    if (state) {
        char buf[32];
        format_number(buf, sizeof(buf), state->resources.cycles);
        char text[48];
        snprintf(text, sizeof(text), LV_SYMBOL_REFRESH " %s", buf);
        lv_label_set_text(s_header_cycles_label, text);
    } else {
        lv_label_set_text(s_header_cycles_label, LV_SYMBOL_REFRESH " 0");
    }
    lv_obj_set_style_text_color(s_header_cycles_label, lv_color_hex(COLOR_SECONDARY), 0);
    lv_obj_set_style_text_font(s_header_cycles_label, &lv_font_montserrat_14, 0);
    lv_obj_align(s_header_cycles_label, LV_ALIGN_TOP_RIGHT, -4, 24);

    // =========================================================================
    // TIER LIST (scrollable)
    // =========================================================================
    lv_obj_t *list_container = lv_obj_create(screen);
    lv_obj_set_size(list_container, LCD_WIDTH, LIST_HEIGHT);
    lv_obj_align(list_container, LV_ALIGN_TOP_MID, 0, HEADER_HEIGHT);
    lv_obj_set_style_bg_color(list_container, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_bg_opa(list_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(list_container, 0, 0);
    lv_obj_set_style_pad_all(list_container, 4, 0);
    lv_obj_set_scroll_dir(list_container, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list_container, LV_SCROLLBAR_MODE_OFF);

    // Tier list flex container
    s_tier_list = lv_obj_create(list_container);
    lv_obj_set_size(s_tier_list, LCD_WIDTH - 8, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(s_tier_list, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_bg_opa(s_tier_list, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_tier_list, 0, 0);
    lv_obj_set_style_pad_all(s_tier_list, 2, 0);
    lv_obj_set_flex_flow(s_tier_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_tier_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_clear_flag(s_tier_list, LV_OBJ_FLAG_SCROLLABLE);

    // Populate list
    refresh_tier_list();

    ESP_LOGI(TAG, "Tiers screen created");
    return screen;
}

void sf_tiers_ui_refresh(void)
{
    if (s_tier_list == NULL) return;

    // Update resources in header
    const sf_game_state_t *state = sf_state_get();
    if (state) {
        if (s_header_cycles_label) {
            char buf[32];
            format_number(buf, sizeof(buf), state->resources.cycles);
            char text[48];
            snprintf(text, sizeof(text), LV_SYMBOL_REFRESH " %s", buf);
            lv_label_set_text(s_header_cycles_label, text);
        }

        if (s_header_ghosts_label) {
            char buf[32];
            format_number(buf, sizeof(buf), state->resources.ghosts);
            char text[48];
            snprintf(text, sizeof(text), LV_SYMBOL_IMAGE " %s", buf);
            lv_label_set_text(s_header_ghosts_label, text);
        }
    }

    refresh_tier_list();
}
