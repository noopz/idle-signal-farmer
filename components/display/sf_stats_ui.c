/**
 * Signal Farmer Stats UI
 *
 * Debug/stats screen showing current game mechanics state:
 * - Upgrade levels (antenna, processor, storage)
 * - RSSI threshold, signal capacity, dedup window
 * - Current multipliers
 * - Activity stats (signals processed, dropped)
 * - Lifetime stats
 */

#include "sf_stats_ui.h"
#include "screen_common.h"
#include "screens.h"
#include "sf_state.h"
#include "sf_mechanics.h"
#include "sf_tiers.h"
#include "esp_log.h"
#include <stdio.h>
#include <inttypes.h>

static const char *TAG = "sf_stats_ui";

// Layout constants (matching sf_upgrades_ui.c)
#define HEADER_HEIGHT    30
#define COLOR_BG         0x0a0e14
#define COLOR_PRIMARY    0x00ff41
#define COLOR_SECONDARY  0x00d4ff
#define COLOR_GHOSTS     0xff00ff
#define COLOR_UI_CHROME  0x1a1a2e

// Screen elements
static lv_obj_t *s_screen = NULL;
static lv_obj_t *s_content_container = NULL;

// Header labels (for resource display)
static lv_obj_t *s_header_cycles_label = NULL;
static lv_obj_t *s_header_ghosts_label = NULL;

// Upgrades section
static lv_obj_t *s_antenna_lvl_label = NULL;
static lv_obj_t *s_processor_lvl_label = NULL;
static lv_obj_t *s_storage_lvl_label = NULL;

// Mechanics section
static lv_obj_t *s_rssi_label = NULL;
static lv_obj_t *s_capacity_label = NULL;
static lv_obj_t *s_dedup_label = NULL;

// Multipliers section
static lv_obj_t *s_speed_mult_label = NULL;
static lv_obj_t *s_rare_mult_label = NULL;
static lv_obj_t *s_diversity_label = NULL;
static lv_obj_t *s_tier_mult_label = NULL;
static lv_obj_t *s_cred_mult_label = NULL;

// Activity section
static lv_obj_t *s_signals_window_label = NULL;
static lv_obj_t *s_signals_dropped_label = NULL;

// Lifetime section
static lv_obj_t *s_devices_seen_label = NULL;
static lv_obj_t *s_total_scans_label = NULL;
static lv_obj_t *s_lifetime_cycles_label = NULL;

// Styles
static lv_style_t s_style_panel;
static lv_style_t s_style_section;
static lv_style_t s_style_label;
static lv_style_t s_style_value;
static bool s_styles_initialized = false;

// =============================================================================
// STYLES
// =============================================================================

static void init_styles(void)
{
    if (s_styles_initialized) return;

    // Panel style (for header - matches upgrades)
    lv_style_init(&s_style_panel);
    lv_style_set_bg_color(&s_style_panel, lv_color_hex(COLOR_UI_CHROME));
    lv_style_set_bg_opa(&s_style_panel, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_panel, 0);
    lv_style_set_radius(&s_style_panel, 0);
    lv_style_set_pad_all(&s_style_panel, 4);

    // Section header style
    lv_style_init(&s_style_section);
    lv_style_set_text_color(&s_style_section, lv_color_hex(COLOR_SECONDARY));
    lv_style_set_text_font(&s_style_section, &lv_font_montserrat_14);

    // Label style (grey)
    lv_style_init(&s_style_label);
    lv_style_set_text_color(&s_style_label, lv_color_hex(0x888888));
    lv_style_set_text_font(&s_style_label, &lv_font_montserrat_14);

    // Value style (bright)
    lv_style_init(&s_style_value);
    lv_style_set_text_color(&s_style_value, lv_color_hex(0xffffff));
    lv_style_set_text_font(&s_style_value, &lv_font_montserrat_14);

    s_styles_initialized = true;
}

// =============================================================================
// BACK BUTTON
// =============================================================================

static void back_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        nav_back();
    }
}

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

static lv_obj_t *create_stat_row(lv_obj_t *parent, const char *label_text, lv_obj_t **value_label_out)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), 20);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *label = lv_label_create(row);
    lv_label_set_text(label, label_text);
    lv_obj_add_style(label, &s_style_label, 0);

    lv_obj_t *value = lv_label_create(row);
    lv_label_set_text(value, "---");
    lv_obj_add_style(value, &s_style_value, 0);

    if (value_label_out) {
        *value_label_out = value;
    }

    return row;
}

static lv_obj_t *create_section_header(lv_obj_t *parent, const char *text)
{
    lv_obj_t *header = lv_label_create(parent);
    lv_label_set_text(header, text);
    lv_obj_add_style(header, &s_style_section, 0);
    lv_obj_set_style_pad_top(header, 8, 0);
    return header;
}

// =============================================================================
// SCREEN CREATION
// =============================================================================

lv_obj_t *sf_stats_ui_create(void)
{
    ESP_LOGI(TAG, "Creating stats screen");

    init_styles();

    // Create screen
    s_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_screen, lv_color_hex(COLOR_BG), 0);

    // === HEADER (30px - single line, matches upgrades screen) ===
    lv_obj_t *header = lv_obj_create(s_screen);
    lv_obj_set_size(header, 240, HEADER_HEIGHT);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_add_style(header, &s_style_panel, 0);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    // Back button
    lv_obj_t *back_btn = lv_btn_create(header);
    lv_obj_set_size(back_btn, 24, 22);
    lv_obj_set_pos(back_btn, 2, 4);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_border_width(back_btn, 1, 0);
    lv_obj_set_style_border_color(back_btn, lv_color_hex(COLOR_PRIMARY), 0);
    lv_obj_set_style_radius(back_btn, 2, 0);
    lv_obj_set_style_pad_all(back_btn, 0, 0);
    lv_obj_add_event_cb(back_btn, back_btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_obj_center(back_label);

    // Title
    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "STATS");
    lv_obj_set_style_text_color(title, lv_color_hex(COLOR_PRIMARY), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(title, 32, 7);

    // Ghosts counter (at position 120)
    s_header_ghosts_label = lv_label_create(header);
    lv_label_set_text(s_header_ghosts_label, LV_SYMBOL_WIFI " 0");
    lv_obj_set_style_text_color(s_header_ghosts_label, lv_color_hex(COLOR_GHOSTS), 0);
    lv_obj_set_style_text_font(s_header_ghosts_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_header_ghosts_label, 120, 7);

    // Cycles counter (at position 175)
    s_header_cycles_label = lv_label_create(header);
    lv_label_set_text(s_header_cycles_label, LV_SYMBOL_REFRESH " 0");
    lv_obj_set_style_text_color(s_header_cycles_label, lv_color_hex(COLOR_SECONDARY), 0);
    lv_obj_set_style_text_font(s_header_cycles_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_header_cycles_label, 175, 7);

    // === CONTENT AREA (scrollable) ===
    // Outer scrollable container
    lv_obj_t *scroll_container = lv_obj_create(s_screen);
    lv_obj_set_size(scroll_container, 240, 320 - HEADER_HEIGHT);
    lv_obj_set_pos(scroll_container, 0, HEADER_HEIGHT);
    lv_obj_set_style_bg_color(scroll_container, lv_color_hex(0x0a0e14), 0);
    lv_obj_set_style_bg_opa(scroll_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scroll_container, 0, 0);
    lv_obj_set_style_pad_all(scroll_container, 8, 0);
    lv_obj_set_scroll_dir(scroll_container, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(scroll_container, LV_SCROLLBAR_MODE_AUTO);

    // Inner content container (grows to fit, not scrollable)
    s_content_container = lv_obj_create(scroll_container);
    lv_obj_remove_style_all(s_content_container);
    lv_obj_set_size(s_content_container, 224, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(s_content_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(s_content_container, 2, 0);
    lv_obj_clear_flag(s_content_container, LV_OBJ_FLAG_SCROLLABLE);

    // --- UPGRADES SECTION ---
    lv_obj_t *upg_header = lv_label_create(s_content_container);
    lv_label_set_text(upg_header, "UPGRADES");
    lv_obj_add_style(upg_header, &s_style_section, 0);

    create_stat_row(s_content_container, "Antenna Level:", &s_antenna_lvl_label);
    create_stat_row(s_content_container, "Processor Level:", &s_processor_lvl_label);
    create_stat_row(s_content_container, "Storage Level:", &s_storage_lvl_label);

    // --- MECHANICS SECTION ---
    create_section_header(s_content_container, "MECHANICS");
    create_stat_row(s_content_container, "RSSI Threshold:", &s_rssi_label);
    create_stat_row(s_content_container, "Signal Capacity:", &s_capacity_label);
    create_stat_row(s_content_container, "Dedup Window:", &s_dedup_label);

    // --- MULTIPLIERS SECTION ---
    create_section_header(s_content_container, "MULTIPLIERS");
    create_stat_row(s_content_container, "Speed:", &s_speed_mult_label);
    create_stat_row(s_content_container, "Rare Find:", &s_rare_mult_label);
    create_stat_row(s_content_container, "Diversity:", &s_diversity_label);
    create_stat_row(s_content_container, "Tier Bonus:", &s_tier_mult_label);
    create_stat_row(s_content_container, "Cred Bonus:", &s_cred_mult_label);

    // --- ACTIVITY SECTION ---
    create_section_header(s_content_container, "ACTIVITY");
    create_stat_row(s_content_container, "Signals (10s):", &s_signals_window_label);
    create_stat_row(s_content_container, "Dropped:", &s_signals_dropped_label);

    // --- LIFETIME SECTION ---
    create_section_header(s_content_container, "LIFETIME");
    create_stat_row(s_content_container, "Devices Seen:", &s_devices_seen_label);
    create_stat_row(s_content_container, "Total Scans:", &s_total_scans_label);
    create_stat_row(s_content_container, "Lifetime Cycles:", &s_lifetime_cycles_label);

    // Initial refresh
    sf_stats_ui_refresh();

    ESP_LOGI(TAG, "Stats screen created");
    return s_screen;
}

void sf_stats_ui_destroy(void)
{
    ESP_LOGI(TAG, "Destroying stats screen");

    s_header_cycles_label = NULL;
    s_header_ghosts_label = NULL;
    s_antenna_lvl_label = NULL;
    s_processor_lvl_label = NULL;
    s_storage_lvl_label = NULL;
    s_rssi_label = NULL;
    s_capacity_label = NULL;
    s_dedup_label = NULL;
    s_speed_mult_label = NULL;
    s_rare_mult_label = NULL;
    s_diversity_label = NULL;
    s_tier_mult_label = NULL;
    s_cred_mult_label = NULL;
    s_signals_window_label = NULL;
    s_signals_dropped_label = NULL;
    s_devices_seen_label = NULL;
    s_total_scans_label = NULL;
    s_lifetime_cycles_label = NULL;
    s_content_container = NULL;
    s_screen = NULL;
}

// Wrapper for navigation system (matches signature expected by nav.c)
lv_obj_t *create_sf_stats_screen(void *data)
{
    (void)data;  // Unused
    return sf_stats_ui_create();
}

// Helper to format large numbers with K/M suffix
static void format_number(char *buf, size_t bufsize, uint64_t value)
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

// Helper to format resource counts with K/M suffix
static void format_resource(char *buf, size_t bufsize, const char *symbol, uint64_t value)
{
    if (value >= 1000000ULL) {
        snprintf(buf, bufsize, "%s %.1fM", symbol, value / 1000000.0);
    } else if (value >= 1000ULL) {
        snprintf(buf, bufsize, "%s %.1fK", symbol, value / 1000.0);
    } else {
        snprintf(buf, bufsize, "%s %" PRIu64, symbol, value);
    }
}

void sf_stats_ui_refresh(void)
{
    if (s_screen == NULL) return;

    char buf[32];

    // Get current state
    const sf_game_state_t *state = sf_state_get();
    sf_multipliers_t mults = {0};
    sf_state_get_multipliers(&mults);

    // Update header resources
    if (state && s_header_cycles_label) {
        format_resource(buf, sizeof(buf), LV_SYMBOL_REFRESH, state->resources.cycles);
        lv_label_set_text(s_header_cycles_label, buf);
    }
    if (state && s_header_ghosts_label) {
        format_resource(buf, sizeof(buf), LV_SYMBOL_WIFI, state->resources.ghosts);
        lv_label_set_text(s_header_ghosts_label, buf);
    }

    // Upgrades
    if (s_antenna_lvl_label) {
        snprintf(buf, sizeof(buf), "%d", sf_get_antenna_level());
        lv_label_set_text(s_antenna_lvl_label, buf);
    }
    if (s_processor_lvl_label) {
        snprintf(buf, sizeof(buf), "%d", sf_get_processor_level());
        lv_label_set_text(s_processor_lvl_label, buf);
    }
    if (s_storage_lvl_label) {
        snprintf(buf, sizeof(buf), "%d", sf_get_storage_level());
        lv_label_set_text(s_storage_lvl_label, buf);
    }

    // Mechanics
    if (s_rssi_label) {
        snprintf(buf, sizeof(buf), "%d dBm", sf_get_rssi_threshold());
        lv_label_set_text(s_rssi_label, buf);
    }
    if (s_capacity_label) {
        snprintf(buf, sizeof(buf), "%lu/sec", (unsigned long)sf_get_signal_capacity());
        lv_label_set_text(s_capacity_label, buf);
    }
    if (s_dedup_label) {
        snprintf(buf, sizeof(buf), "%lu sec", (unsigned long)sf_get_dedup_window());
        lv_label_set_text(s_dedup_label, buf);
    }

    // Multipliers
    if (s_speed_mult_label) {
        snprintf(buf, sizeof(buf), "%.0f%%", mults.speed_mult * 100.0f);
        lv_label_set_text(s_speed_mult_label, buf);
    }
    if (s_rare_mult_label) {
        snprintf(buf, sizeof(buf), "+%.0f%%", (mults.rare_find_mult - 1.0f) * 100.0f);
        lv_label_set_text(s_rare_mult_label, buf);
    }
    if (s_diversity_label) {
        snprintf(buf, sizeof(buf), "+%.0f%%", (mults.diversity_mult - 1.0f) * 100.0f);
        lv_label_set_text(s_diversity_label, buf);
    }
    if (s_tier_mult_label) {
        float tier_mult = sf_get_tier_cycle_multiplier();
        if (tier_mult > 1.0f) {
            snprintf(buf, sizeof(buf), "+%.0f%%", (tier_mult - 1.0f) * 100.0f);
        } else {
            snprintf(buf, sizeof(buf), "---");
        }
        lv_label_set_text(s_tier_mult_label, buf);
    }
    if (s_cred_mult_label) {
        if (mults.cred_mult > 0.0f) {
            snprintf(buf, sizeof(buf), "+%.0f%%", mults.cred_mult * 100.0f);
        } else {
            snprintf(buf, sizeof(buf), "---");
        }
        lv_label_set_text(s_cred_mult_label, buf);
    }

    // Activity
    if (s_signals_window_label) {
        snprintf(buf, sizeof(buf), "%lu", (unsigned long)sf_get_signals_in_window());
        lv_label_set_text(s_signals_window_label, buf);
    }
    if (s_signals_dropped_label) {
        sf_signal_stats_t stats;
        sf_get_signal_stats(&stats);
        format_number(buf, sizeof(buf), stats.total_dropped);
        lv_label_set_text(s_signals_dropped_label, buf);
    }

    // Lifetime
    if (s_devices_seen_label && state) {
        format_number(buf, sizeof(buf), state->total_devices_seen);
        lv_label_set_text(s_devices_seen_label, buf);
    }
    if (s_total_scans_label && state) {
        format_number(buf, sizeof(buf), state->total_scans);
        lv_label_set_text(s_total_scans_label, buf);
    }
    if (s_lifetime_cycles_label && state) {
        format_number(buf, sizeof(buf), state->lifetime_cycles);
        lv_label_set_text(s_lifetime_cycles_label, buf);
    }
}
