/**
 * Signal Farmer Upgrades UI - Purchase Screen
 *
 * Implements the upgrades purchase screen with cyberpunk styling:
 * - Header with back button and resource counters
 * - Category tabs (ANTENNA, CPU, STORAGE)
 * - Scrollable upgrade list with status indicators
 * - Stats footer showing current bonuses
 */

#include "sf_upgrades_ui.h"
#include "sf_ui.h"
#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "sf_state.h"
#include "sf_tiers.h"
#include "sf_upgrades.h"
#include "sf_mechanics.h"
#include "lvgl.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static const char *TAG = "sf_upgrades_ui";

// =============================================================================
// COLOR SCHEME (matching sf_ui.c)
// =============================================================================
#define COLOR_BG         0x0a0e14  // Deep black background
#define COLOR_PRIMARY    0x00ff41  // Matrix green
#define COLOR_SECONDARY  0x00d4ff  // Cyan (cycles)
#define COLOR_GHOSTS     0xff00ff  // Magenta (ghosts)
#define COLOR_UI_CHROME  0x1a1a2e  // Dark blue-gray (UI panels)
#define COLOR_COMMON     0xaaaaaa  // Gray (brighter for readability)
#define COLOR_LOCKED     0x444444  // Dark gray (locked)
#define COLOR_AVAILABLE  0x00d4ff  // Cyan (available)
#define COLOR_OWNED      0x00ff41  // Green (owned)
#define COLOR_MAXED      0xffd700  // Gold (maxed)

// =============================================================================
// LAYOUT CONSTANTS
// =============================================================================
#define HEADER_HEIGHT    30
#define TAB_HEIGHT       35
#define FOOTER_HEIGHT    30
#define LIST_HEIGHT      (LCD_HEIGHT - HEADER_HEIGHT - TAB_HEIGHT - FOOTER_HEIGHT)

// =============================================================================
// STYLE DEFINITIONS
// =============================================================================
static bool s_sf_upgrades_styles_initialized = false;
static lv_style_t s_style_sf_upgrades_screen_bg;
static lv_style_t s_style_sf_upgrades_panel;      // For header, tab bar, footer
static lv_style_t s_style_sf_upgrades_button;
static lv_style_t s_style_sf_upgrades_tab_active;
static lv_style_t s_style_sf_upgrades_label_primary;   // Green
static lv_style_t s_style_sf_upgrades_label_secondary; // Cyan (cycles)
static lv_style_t s_style_sf_upgrades_label_ghosts;    // Magenta
static lv_style_t s_style_sf_upgrades_label_muted;     // Gray

// =============================================================================
// UI STATE
// =============================================================================
static lv_obj_t *s_header_cycles_label = NULL;
static lv_obj_t *s_header_ghosts_label = NULL;
static lv_obj_t *s_tab_buttons[4] = {NULL};
static lv_obj_t *s_upgrade_list = NULL;
static lv_obj_t *s_stats_footer = NULL;

static sf_upgrade_category_t s_current_category = UPGRADE_CAT_ANTENNA;
static lv_timer_t *s_deferred_refresh_timer = NULL;

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

/**
 * Format large numbers with K/M suffixes
 */
static void format_number(char *buf, size_t bufsize, uint64_t value)
{
    if (value >= 1000000000) {
        snprintf(buf, bufsize, "%.1fB", value / 1000000000.0);
    } else if (value >= 1000000) {
        snprintf(buf, bufsize, "%.1fM", value / 1000000.0);
    } else if (value >= 1000) {
        snprintf(buf, bufsize, "%.1fK", value / 1000.0);
    } else {
        snprintf(buf, bufsize, "%llu", (unsigned long long)value);
    }
}

/**
 * Get status icon for upgrade
 */
static const char* get_upgrade_status_icon(const sf_upgrade_def_t *upgrade, uint8_t level, bool unlocked, bool can_afford)
{
    if (level >= upgrade->max_level) {
        return LV_SYMBOL_OK;  // Maxed (checkmark)
    } else if (!unlocked) {
        return "[L]";  // Locked
    } else if (level > 0) {
        return LV_SYMBOL_CHARGE;  // Owned (partial)
    } else {
        return LV_SYMBOL_PLUS;  // Available
    }
    return "";  // Default return
}

/**
 * Get color for upgrade based on status
 */
static uint32_t get_upgrade_color(const sf_upgrade_def_t *upgrade, uint8_t level, bool unlocked, bool can_afford)
{
    if (level >= upgrade->max_level) {
        return COLOR_MAXED;  // Gold for maxed
    } else if (!unlocked) {
        return COLOR_LOCKED;  // Dark gray for locked
    } else if (can_afford) {
        return COLOR_AVAILABLE;  // Cyan for affordable
    } else if (level > 0) {
        return COLOR_OWNED;  // Green for owned
    } else {
        return COLOR_COMMON;  // Gray for unaffordable
    }
}

// =============================================================================
// FORWARD DECLARATIONS
// =============================================================================
static void refresh_upgrade_list(void);
static void refresh_stats_footer(void);
static void deferred_refresh_timer_cb(lv_timer_t *timer);

// =============================================================================
// STYLE INITIALIZATION
// =============================================================================

static void init_sf_upgrades_styles(void)
{
    if (s_sf_upgrades_styles_initialized) return;

    ESP_LOGI(TAG, "Initializing SF Upgrades styles");

    // Screen background - MUST be fully opaque
    lv_style_init(&s_style_sf_upgrades_screen_bg);
    lv_style_set_bg_color(&s_style_sf_upgrades_screen_bg, lv_color_hex(COLOR_BG));
    lv_style_set_bg_opa(&s_style_sf_upgrades_screen_bg, LV_OPA_COVER);
    lv_style_set_pad_all(&s_style_sf_upgrades_screen_bg, 0);

    // Panel (header, tab bar, footer) - MUST be fully opaque
    lv_style_init(&s_style_sf_upgrades_panel);
    lv_style_set_bg_color(&s_style_sf_upgrades_panel, lv_color_hex(COLOR_UI_CHROME));
    lv_style_set_bg_opa(&s_style_sf_upgrades_panel, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_sf_upgrades_panel, 0);
    lv_style_set_radius(&s_style_sf_upgrades_panel, 0);

    // Button (back button, inactive tab buttons) - MUST be fully opaque
    lv_style_init(&s_style_sf_upgrades_button);
    lv_style_set_bg_color(&s_style_sf_upgrades_button, lv_color_hex(COLOR_BG));
    lv_style_set_bg_opa(&s_style_sf_upgrades_button, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_sf_upgrades_button, 1);
    lv_style_set_border_color(&s_style_sf_upgrades_button, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_radius(&s_style_sf_upgrades_button, 2);

    // Active tab button - MUST be fully opaque
    lv_style_init(&s_style_sf_upgrades_tab_active);
    lv_style_set_bg_color(&s_style_sf_upgrades_tab_active, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_bg_opa(&s_style_sf_upgrades_tab_active, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_sf_upgrades_tab_active, 1);
    lv_style_set_border_color(&s_style_sf_upgrades_tab_active, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_radius(&s_style_sf_upgrades_tab_active, 3);

    // Labels
    lv_style_init(&s_style_sf_upgrades_label_primary);
    lv_style_set_text_color(&s_style_sf_upgrades_label_primary, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_text_font(&s_style_sf_upgrades_label_primary, &lv_font_montserrat_14);

    lv_style_init(&s_style_sf_upgrades_label_secondary);
    lv_style_set_text_color(&s_style_sf_upgrades_label_secondary, lv_color_hex(COLOR_SECONDARY));
    lv_style_set_text_font(&s_style_sf_upgrades_label_secondary, &lv_font_montserrat_14);

    lv_style_init(&s_style_sf_upgrades_label_ghosts);
    lv_style_set_text_color(&s_style_sf_upgrades_label_ghosts, lv_color_hex(COLOR_GHOSTS));
    lv_style_set_text_font(&s_style_sf_upgrades_label_ghosts, &lv_font_montserrat_14);

    lv_style_init(&s_style_sf_upgrades_label_muted);
    lv_style_set_text_color(&s_style_sf_upgrades_label_muted, lv_color_hex(COLOR_COMMON));
    lv_style_set_text_font(&s_style_sf_upgrades_label_muted, &lv_font_montserrat_14);

    s_sf_upgrades_styles_initialized = true;
}

// =============================================================================
// SCREEN DELETE CALLBACK
// =============================================================================

static void screen_delete_cb(lv_event_t *e)
{
    (void)e;
    ESP_LOGI(TAG, "SF Upgrades screen deleted - resetting static pointers");

    // Cancel any pending deferred refresh
    if (s_deferred_refresh_timer != NULL) {
        lv_timer_delete(s_deferred_refresh_timer);
        s_deferred_refresh_timer = NULL;
    }

    s_header_cycles_label = NULL;
    s_header_ghosts_label = NULL;
    s_tab_buttons[0] = NULL;
    s_tab_buttons[1] = NULL;
    s_tab_buttons[2] = NULL;
    s_tab_buttons[3] = NULL;
    s_upgrade_list = NULL;
    s_stats_footer = NULL;
}

/**
 * Deferred timer callback to populate upgrade list after screen transition
 * This prevents SPI burst during screen load
 */
static void deferred_refresh_timer_cb(lv_timer_t *timer)
{
    (void)timer;

    // Cancel timer - one-shot
    if (s_deferred_refresh_timer != NULL) {
        lv_timer_delete(s_deferred_refresh_timer);
        s_deferred_refresh_timer = NULL;
    }

    // Now populate the list and update resources
    if (s_upgrade_list != NULL) {
        // Update header resources from current state
        const sf_game_state_t *state = sf_state_get();
        if (state != NULL && s_header_cycles_label != NULL) {
            char buf[32];
            format_number(buf, sizeof(buf), state->resources.cycles);
            char text[48];
            snprintf(text, sizeof(text), LV_SYMBOL_REFRESH " %s", buf);
            lv_label_set_text(s_header_cycles_label, text);

            format_number(buf, sizeof(buf), state->resources.ghosts);
            snprintf(text, sizeof(text), LV_SYMBOL_WIFI " %s", buf);
            lv_label_set_text(s_header_ghosts_label, text);
        }

        refresh_upgrade_list();
        refresh_stats_footer();
    }
}

// =============================================================================
// EVENT CALLBACKS
// =============================================================================

/**
 * Back button callback
 */
static void back_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Back button clicked");
        nav_back();
    }
}

/**
 * Tab button callback
 */
static void tab_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        sf_upgrade_category_t *category = (sf_upgrade_category_t *)lv_event_get_user_data(e);

        if (category == NULL) {
            return;
        }

        ESP_LOGI(TAG, "Tab clicked: category=%d", *category);
        s_current_category = *category;

        // Update tab button styles
        for (int i = 0; i < 4; i++) {
            if (s_tab_buttons[i] != NULL) {
                if (i == s_current_category) {
                    lv_obj_set_style_bg_color(s_tab_buttons[i], lv_color_hex(COLOR_PRIMARY), 0);
                    lv_obj_set_style_text_color(lv_obj_get_child(s_tab_buttons[i], 0), lv_color_hex(COLOR_BG), 0);
                } else {
                    lv_obj_set_style_bg_color(s_tab_buttons[i], lv_color_hex(COLOR_BG), 0);
                    lv_obj_set_style_text_color(lv_obj_get_child(s_tab_buttons[i], 0), lv_color_hex(COLOR_PRIMARY), 0);
                }
            }
        }

        // Refresh list
        refresh_upgrade_list();
    }
}

/**
 * Upgrade item clicked callback
 */
static void upgrade_item_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        const sf_upgrade_def_t *upgrade = (const sf_upgrade_def_t *)lv_event_get_user_data(e);

        if (upgrade == NULL) {
            return;
        }

        uint8_t current_level = sf_upgrade_get_level(upgrade->tier, upgrade->category, upgrade->slot);

        // Check if can purchase
        if (!sf_upgrade_can_afford(upgrade, current_level)) {
            ESP_LOGW(TAG, "Cannot afford upgrade: %s", upgrade->name);
            return;
        }

        // Attempt purchase
        esp_err_t err = sf_upgrade_purchase(upgrade);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Successfully purchased upgrade: %s", upgrade->name);

            // Refresh UI
            sf_upgrades_ui_refresh();

            // TODO: Play success sound/animation
        } else {
            ESP_LOGE(TAG, "Failed to purchase upgrade: %s (err=%d)", upgrade->name, err);
        }
    }
}

// =============================================================================
// UI REFRESH FUNCTIONS
// =============================================================================

/**
 * Refresh the upgrade list for current category
 * OPTIMIZED: Each item uses only 2 labels instead of 5 to reduce object count
 *
 * Dynamically shows upgrades from the currently active tier, pulling names
 * and costs from the tier definition in sf_tiers.c
 */
static void refresh_upgrade_list(void)
{
    if (s_upgrade_list == NULL) {
        return;
    }

    // Clear existing list
    lv_obj_clean(s_upgrade_list);

    // Get current tier
    uint8_t tier_id = sf_tier_get_current();
    const sf_tier_def_t *tier = sf_tier_get_def(tier_id);

    if (tier == NULL) {
        ESP_LOGW(TAG, "Invalid tier: %d", tier_id);
        return;
    }

    ESP_LOGI(TAG, "Refreshing upgrade list: tier=%d (%s), category=%d",
             tier_id, tier->name, s_current_category);

    // Iterate through all upgrades in current tier
    for (uint8_t i = 0; i < tier->upgrade_count; i++) {
        const sf_upgrade_def_t *upgrade = &tier->upgrades[i];

        // Filter by category
        if (upgrade->category != s_current_category) {
            continue;
        }

        // Get upgrade status
        uint8_t level = sf_upgrade_get_level(upgrade->tier, upgrade->category, upgrade->slot);
        bool unlocked = (upgrade->prereq_slot == 0xFF) ||
                       (sf_upgrade_get_level(upgrade->tier, upgrade->category, upgrade->prereq_slot) >= upgrade->prereq_level);
        bool can_afford = sf_upgrade_can_afford(upgrade, level);
        bool is_maxed = (level >= upgrade->max_level);
        uint32_t color = get_upgrade_color(upgrade, level, unlocked, can_afford);

        // Create list item container - minimal styling
        lv_obj_t *item = lv_obj_create(s_upgrade_list);
        lv_obj_set_size(item, LCD_WIDTH - 20, 44);
        lv_obj_set_style_bg_color(item, lv_color_hex(COLOR_UI_CHROME), 0);
        lv_obj_set_style_bg_opa(item, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(item, 1, 0);
        lv_obj_set_style_border_color(item, lv_color_hex(color), 0);
        lv_obj_set_style_radius(item, 4, 0);
        lv_obj_set_style_pad_all(item, 4, 0);
        lv_obj_clear_flag(item, LV_OBJ_FLAG_SCROLLABLE);

        // Make clickable if can afford, but allow scroll gestures to bubble up
        if (can_afford && !is_maxed) {
            lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
            lv_obj_add_event_cb(item, upgrade_item_cb, LV_EVENT_CLICKED, (void*)upgrade);
        }

        // Calculate cost for next level using 1:3:9 ratio
        // Level 0 → 1: base × 1
        // Level 1 → 2: base × 3
        // Level 2 → 3: base × 9
        char cost_str[24];
        if (is_maxed) {
            snprintf(cost_str, sizeof(cost_str), "MAX");
        } else if (!unlocked) {
            snprintf(cost_str, sizeof(cost_str), "Lv.%d req", upgrade->prereq_level);
        } else {
            // Calculate cost using SF_COST_MULTIPLIER (3.0f) from sf_balance.h
            double cycles = (double)upgrade->base_cost_cycles * pow(upgrade->cost_multiplier, level);
            double ghosts = (double)upgrade->base_cost_ghosts * pow(upgrade->cost_multiplier, level);

            if ((uint16_t)ghosts > 0) {
                char buf[16];
                format_number(buf, sizeof(buf), (uint64_t)ghosts);
                snprintf(cost_str, sizeof(cost_str), "%s" LV_SYMBOL_WIFI, buf);
            } else {
                char buf[16];
                format_number(buf, sizeof(buf), (uint64_t)cycles);
                snprintf(cost_str, sizeof(cost_str), "%s" LV_SYMBOL_REFRESH, buf);
            }
        }

        // TOP LINE: "[icon] Name              Lv.X/Y"
        char top_line[80];
        const char *icon = get_upgrade_status_icon(upgrade, level, unlocked, can_afford);
        snprintf(top_line, sizeof(top_line), "%s %-16.16s Lv.%d/%d",
                 icon, upgrade->name, level, upgrade->max_level);

        lv_obj_t *top_label = lv_label_create(item);
        lv_label_set_text(top_label, top_line);
        lv_obj_set_style_text_color(top_label, lv_color_hex(color), 0);
        lv_obj_set_style_text_font(top_label, &lv_font_montserrat_14, 0);
        lv_obj_align(top_label, LV_ALIGN_TOP_LEFT, 0, 0);

        // BOTTOM LINE: "Description              [cost]"
        char bottom_line[80];
        snprintf(bottom_line, sizeof(bottom_line), "%-20.20s %s",
                 upgrade->description, cost_str);

        lv_obj_t *bottom_label = lv_label_create(item);
        lv_label_set_text(bottom_label, bottom_line);
        lv_obj_set_style_text_color(bottom_label, lv_color_hex(COLOR_COMMON), 0);
        lv_obj_set_style_text_font(bottom_label, &lv_font_montserrat_14, 0);
        lv_obj_align(bottom_label, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    }
}

/**
 * Refresh the stats footer
 */
static void refresh_stats_footer(void)
{
    if (s_stats_footer == NULL) {
        return;
    }

    // Get multipliers
    sf_multipliers_t mults;
    sf_state_get_multipliers(&mults);

    // Format stats based on category
    char stats_text[128];
    switch (s_current_category) {
        case UPGRADE_CAT_ANTENNA:
            snprintf(stats_text, sizeof(stats_text), "RSSI: %d dBm", sf_get_rssi_threshold());
            break;
        case UPGRADE_CAT_PROCESSOR:
            snprintf(stats_text, sizeof(stats_text), "Cap: %lu sig/sec", (unsigned long)sf_get_signal_capacity());
            break;
        case UPGRADE_CAT_STORAGE:
            snprintf(stats_text, sizeof(stats_text), "Dedup: %lus", (unsigned long)sf_get_dedup_window());
            break;
        default:
            snprintf(stats_text, sizeof(stats_text), "Stats");
            break;
    }

    lv_label_set_text(s_stats_footer, stats_text);
}

// =============================================================================
// SCREEN CREATION
// =============================================================================

lv_obj_t *create_sf_upgrades_screen(void *data)
{
    (void)data;
    ESP_LOGI(TAG, "Creating Signal Farmer upgrades screen");

    // Reset category to ANTENNA when screen is created
    // This ensures visual tab state matches internal state
    s_current_category = UPGRADE_CAT_ANTENNA;

    // Initialize styles (only once)
    init_sf_upgrades_styles();

    // Create main screen
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &s_style_sf_upgrades_screen_bg, 0);
    lv_obj_add_event_cb(screen, screen_delete_cb, LV_EVENT_DELETE, NULL);

    // =========================================================================
    // HEADER (30px) - Back button and Resources
    // =========================================================================
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, LCD_WIDTH, HEADER_HEIGHT);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_add_style(header, &s_style_sf_upgrades_panel, 0);
    lv_obj_set_style_pad_all(header, 4, 0);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    // Back button - extend into corner for easier touch
    lv_obj_t *back_btn = lv_button_create(header);
    lv_obj_set_size(back_btn, 48, 24);
    lv_obj_set_pos(back_btn, -4, -4);  // Extend into padding area
    lv_obj_add_style(back_btn, &s_style_sf_upgrades_button, 0);
    lv_obj_add_event_cb(back_btn, back_btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_add_style(back_label, &s_style_sf_upgrades_label_primary, 0);
    lv_obj_center(back_label);

    // Title
    lv_obj_t *title_label = lv_label_create(header);
    lv_label_set_text(title_label, "UPGRADES");
    lv_obj_add_style(title_label, &s_style_sf_upgrades_label_primary, 0);
    lv_obj_align(title_label, LV_ALIGN_LEFT_MID, 38, 0);

    // Ghosts counter (fixed position X=120)
    s_header_ghosts_label = lv_label_create(header);
    lv_label_set_text(s_header_ghosts_label, LV_SYMBOL_WIFI " 0");
    lv_obj_set_style_text_color(s_header_ghosts_label, lv_color_hex(COLOR_GHOSTS), 0);
    lv_obj_set_style_text_font(s_header_ghosts_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_header_ghosts_label, 120, 5);

    // Cycles counter (fixed position X=175)
    s_header_cycles_label = lv_label_create(header);
    lv_label_set_text(s_header_cycles_label, LV_SYMBOL_REFRESH " 0");
    lv_obj_set_style_text_color(s_header_cycles_label, lv_color_hex(COLOR_SECONDARY), 0);
    lv_obj_set_style_text_font(s_header_cycles_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_header_cycles_label, 175, 5);

    // =========================================================================
    // CATEGORY TABS (35px)
    // =========================================================================
    lv_obj_t *tab_bar = lv_obj_create(screen);
    lv_obj_set_size(tab_bar, LCD_WIDTH, TAB_HEIGHT);
    lv_obj_align(tab_bar, LV_ALIGN_TOP_MID, 0, HEADER_HEIGHT);
    lv_obj_add_style(tab_bar, &s_style_sf_upgrades_panel, 0);
    lv_obj_set_style_pad_all(tab_bar, 3, 0);
    lv_obj_clear_flag(tab_bar, LV_OBJ_FLAG_SCROLLABLE);

    const char *tab_labels[] = {"ANTENNA", "CPU", "STORAGE"};
    static sf_upgrade_category_t tab_categories[] = {
        UPGRADE_CAT_ANTENNA,
        UPGRADE_CAT_PROCESSOR,
        UPGRADE_CAT_STORAGE
    };

    for (int i = 0; i < 3; i++) {
        s_tab_buttons[i] = lv_button_create(tab_bar);
        lv_obj_set_size(s_tab_buttons[i], 76, 28);
        lv_obj_set_pos(s_tab_buttons[i], 2 + (i * 79), 2);
        lv_obj_add_event_cb(s_tab_buttons[i], tab_btn_cb, LV_EVENT_CLICKED, (void*)&tab_categories[i]);

        // Set initial style (first tab selected)
        if (i == 0) {
            lv_obj_add_style(s_tab_buttons[i], &s_style_sf_upgrades_tab_active, 0);
        } else {
            lv_obj_add_style(s_tab_buttons[i], &s_style_sf_upgrades_button, 0);
            lv_obj_set_style_radius(s_tab_buttons[i], 3, 0);
        }

        lv_obj_t *tab_label = lv_label_create(s_tab_buttons[i]);
        lv_label_set_text(tab_label, tab_labels[i]);
        if (i == 0) {
            lv_obj_set_style_text_color(tab_label, lv_color_hex(COLOR_BG), 0);
            lv_obj_set_style_text_font(tab_label, &lv_font_montserrat_14, 0);
        } else {
            lv_obj_add_style(tab_label, &s_style_sf_upgrades_label_primary, 0);
        }
        lv_obj_center(tab_label);
    }

    // =========================================================================
    // UPGRADE LIST (scrollable)
    // =========================================================================
    lv_obj_t *list_container = lv_obj_create(screen);
    lv_obj_set_size(list_container, LCD_WIDTH, LIST_HEIGHT);
    lv_obj_align(list_container, LV_ALIGN_TOP_MID, 0, HEADER_HEIGHT + TAB_HEIGHT);
    lv_obj_set_style_bg_color(list_container, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_bg_opa(list_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(list_container, 0, 0);
    lv_obj_set_style_radius(list_container, 0, 0);
    lv_obj_set_style_pad_all(list_container, 4, 0);
    // Re-enabled after event-driven updates and solid backgrounds - no scrollbar to reduce redraws
    lv_obj_set_scroll_dir(list_container, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list_container, LV_SCROLLBAR_MODE_OFF);

    // Upgrade list (items will be added dynamically)
    s_upgrade_list = lv_obj_create(list_container);
    lv_obj_set_size(s_upgrade_list, LCD_WIDTH - 8, LV_SIZE_CONTENT);
    lv_obj_align(s_upgrade_list, LV_ALIGN_TOP_LEFT, 0, 0);
    // Use solid background instead of transparent to reduce blending operations
    lv_obj_set_style_bg_color(s_upgrade_list, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_bg_opa(s_upgrade_list, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_upgrade_list, 0, 0);
    lv_obj_set_style_pad_all(s_upgrade_list, 2, 0);
    lv_obj_set_flex_flow(s_upgrade_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_upgrade_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_clear_flag(s_upgrade_list, LV_OBJ_FLAG_SCROLLABLE);

    // =========================================================================
    // STATS FOOTER (30px)
    // =========================================================================
    lv_obj_t *footer = lv_obj_create(screen);
    lv_obj_set_size(footer, LCD_WIDTH, FOOTER_HEIGHT);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_style(footer, &s_style_sf_upgrades_panel, 0);
    lv_obj_set_style_pad_all(footer, 4, 0);
    lv_obj_clear_flag(footer, LV_OBJ_FLAG_SCROLLABLE);

    s_stats_footer = lv_label_create(footer);
    lv_label_set_text(s_stats_footer, "Loading...");
    lv_obj_add_style(s_stats_footer, &s_style_sf_upgrades_label_primary, 0);
    lv_obj_center(s_stats_footer);

    // Defer list population to avoid SPI burst during screen transition
    // Wait 100ms for screen to stabilize before populating
    s_deferred_refresh_timer = lv_timer_create(deferred_refresh_timer_cb, 100, NULL);

    ESP_LOGI(TAG, "Signal Farmer upgrades screen created successfully");
    return screen;
}

void sf_upgrades_ui_refresh(void)
{
    // Check if screen is currently active
    if (s_upgrade_list == NULL) {
        return;
    }

    // Get current game state
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        return;
    }

    // Update resource counters
    char buf[32];

    // Cycles
    format_number(buf, sizeof(buf), state->resources.cycles);
    char cycles_text[48];
    snprintf(cycles_text, sizeof(cycles_text), LV_SYMBOL_REFRESH " %s", buf);
    lv_label_set_text(s_header_cycles_label, cycles_text);

    // Ghosts
    format_number(buf, sizeof(buf), state->resources.ghosts);
    char ghosts_text[48];
    snprintf(ghosts_text, sizeof(ghosts_text), LV_SYMBOL_WIFI " %s", buf);
    lv_label_set_text(s_header_ghosts_label, ghosts_text);

    // Refresh upgrade list and stats
    refresh_upgrade_list();
    refresh_stats_footer();
}
