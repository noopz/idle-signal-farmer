/**
 * Signal Farmer UI - Main Game Screen
 *
 * Implements the main farming screen with cyberpunk styling:
 * - Header with location and resource counters
 * - Scanner area with animation and progress
 * - Scrolling recent catch feed
 * - Navigation bar with buttons
 */

#include "sf_ui.h"
#include "sf_upgrades_ui.h"
#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "sf_state.h"
#include "sf_tiers.h"
#include "sf_rewards.h"
#include "sf_mechanics.h"
#include "ble_scanner.h"
#include "lvgl.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>

static const char *TAG = "sf_ui";

// =============================================================================
// CYBERPUNK COLOR SCHEME
// =============================================================================
#define COLOR_BG         0x0a0e14  // Deep black background
#define COLOR_PRIMARY    0x00ff41  // Matrix green (primary text)
#define COLOR_SECONDARY  0x00d4ff  // Cyan (cycles)
#define COLOR_GHOSTS     0xff00ff  // Magenta (ghosts)
#define COLOR_EXPLOITS   0xffd700  // Gold (exploits)
#define COLOR_UI_CHROME  0x1a1a2e  // Dark blue-gray (UI panels)
#define COLOR_COMMON     0xaaaaaa  // Gray (brighter for readability)
#define COLOR_UNCOMMON   0x00ff41  // Green
#define COLOR_RARE       0x00d4ff  // Cyan
#define COLOR_EPIC       0xff00ff  // Magenta
#define COLOR_LEGENDARY  0xffd700  // Gold

// =============================================================================
// LAYOUT CONSTANTS (320x240 portrait, rotated to 240x320)
// =============================================================================
#define HEADER_HEIGHT    50
#define NAV_BAR_HEIGHT   40
#define SCANNER_HEIGHT   75
#define FEED_HEIGHT      (LCD_HEIGHT - HEADER_HEIGHT - SCANNER_HEIGHT - NAV_BAR_HEIGHT)

// =============================================================================
// STYLE DEFINITIONS
// =============================================================================
static bool s_sf_styles_initialized = false;
static lv_style_t s_style_sf_screen_bg;
static lv_style_t s_style_sf_panel;      // For header, nav bar, etc
static lv_style_t s_style_sf_button;
static lv_style_t s_style_sf_feed_item;
static lv_style_t s_style_sf_label_primary;   // Green
static lv_style_t s_style_sf_label_secondary; // Cyan (cycles)
static lv_style_t s_style_sf_label_ghosts;    // Magenta
static lv_style_t s_style_sf_label_muted;     // Gray

// =============================================================================
// UI STATE
// =============================================================================
static lv_obj_t *s_header_cycles_label = NULL;
static lv_obj_t *s_header_ghosts_label = NULL;
static lv_obj_t *s_header_exploits_label = NULL;
static lv_obj_t *s_location_label = NULL;
static lv_obj_t *s_scan_status_label = NULL;
static lv_obj_t *s_signal_count_label = NULL;  // Replaced progress bar
static lv_obj_t *s_signal_activity_label = NULL;  // Animated activity dots
static lv_obj_t *s_mechanics_stats_label = NULL;  // RSSI threshold + capacity
static lv_obj_t *s_cps_label = NULL;
static lv_obj_t *s_antenna_icon = NULL;

// Animation state for activity indicator
static uint8_t s_activity_frame = 0;
static lv_obj_t *s_feed_list = NULL;
static lv_obj_t *s_feed_container = NULL;

static bool s_scanning = false;

// Dirty tracking - cache previous values to avoid unnecessary LVGL updates
// This is CRITICAL: LVGL redraws trigger SPI DMA which conflicts with BLE
static uint64_t s_last_cycles = UINT64_MAX;
static uint64_t s_last_ghosts = UINT64_MAX;
static uint64_t s_last_exploits = UINT64_MAX;
static uint8_t s_last_tier = UINT8_MAX;
static float s_last_cps = -1.0f;  // Track CPS to avoid unnecessary updates

// =============================================================================
// FEED DATA STRUCTURE (separate from UI)
// =============================================================================
#define MAX_FEED_ENTRIES 20
#define FEED_ENTRY_HEIGHT 32
#define FEED_LOAD_THRESHOLD 80
#define FEED_UNLOAD_THRESHOLD 160

typedef struct {
    char name[32];
    sf_rarity_t rarity;
    uint64_t cycles_reward;
    uint32_t timestamp;
    bool valid;
} sf_feed_entry_t;

static sf_feed_entry_t s_feed_data[MAX_FEED_ENTRIES];
static uint8_t s_feed_count = 0;
static int32_t s_feed_top_loaded = 0;
static int32_t s_feed_bottom_loaded = -1;
static bool s_feed_scroll_update_running = false;
static bool s_feed_dirty = false;  // Set when feed data changes, cleared after UI update
static uint32_t s_last_feed_update_ms = 0;  // Throttle feed updates

#define FEED_UPDATE_THROTTLE_MS 2000  // Only update feed UI every 2 seconds max
#define FEED_VISIBLE_ITEMS 6  // Only show 6 items to reduce redraw area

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
 * Get rarity color for Signal Farmer
 */
static uint32_t get_sf_rarity_color(sf_rarity_t rarity)
{
    switch (rarity) {
        case RARITY_COMMON:    return COLOR_COMMON;
        case RARITY_UNCOMMON:  return COLOR_UNCOMMON;
        case RARITY_RARE:      return COLOR_RARE;
        case RARITY_EPIC:      return COLOR_EPIC;
        case RARITY_LEGENDARY: return COLOR_LEGENDARY;
        default:               return COLOR_PRIMARY;
    }
}

/**
 * Get rarity symbol - simple ASCII for clarity
 */
static const char* get_rarity_symbol(sf_rarity_t rarity)
{
    switch (rarity) {
        case RARITY_COMMON:    return ".";
        case RARITY_UNCOMMON:  return "+";
        case RARITY_RARE:      return "*";
        case RARITY_EPIC:      return "!";
        case RARITY_LEGENDARY: return "#";
        default:               return "?";
    }
}

// =============================================================================
// FORWARD DECLARATIONS
// =============================================================================
static lv_obj_t *load_feed_item(lv_obj_t *parent, int32_t index);
static void update_feed_scroll(lv_obj_t *container);
static void feed_scroll_event_cb(lv_event_t *e);

// =============================================================================
// STYLE INITIALIZATION
// =============================================================================

static void init_sf_styles(void)
{
    if (s_sf_styles_initialized) return;

    ESP_LOGI(TAG, "Initializing SF styles");

    // Screen background - MUST be fully opaque
    lv_style_init(&s_style_sf_screen_bg);
    lv_style_set_bg_color(&s_style_sf_screen_bg, lv_color_hex(COLOR_BG));
    lv_style_set_bg_opa(&s_style_sf_screen_bg, LV_OPA_COVER);
    lv_style_set_pad_all(&s_style_sf_screen_bg, 0);

    // Panel (header, nav bar, feed container) - MUST be fully opaque
    lv_style_init(&s_style_sf_panel);
    lv_style_set_bg_color(&s_style_sf_panel, lv_color_hex(COLOR_UI_CHROME));
    lv_style_set_bg_opa(&s_style_sf_panel, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_sf_panel, 0);
    lv_style_set_radius(&s_style_sf_panel, 0);

    // Button - MUST be fully opaque
    lv_style_init(&s_style_sf_button);
    lv_style_set_bg_color(&s_style_sf_button, lv_color_hex(COLOR_BG));
    lv_style_set_bg_opa(&s_style_sf_button, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_sf_button, 1);
    lv_style_set_border_color(&s_style_sf_button, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_radius(&s_style_sf_button, 4);

    // Feed item - use solid background to avoid blending operations
    lv_style_init(&s_style_sf_feed_item);
    lv_style_set_bg_color(&s_style_sf_feed_item, lv_color_hex(COLOR_UI_CHROME));
    lv_style_set_bg_opa(&s_style_sf_feed_item, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_sf_feed_item, 0);
    lv_style_set_pad_all(&s_style_sf_feed_item, 2);

    // Labels
    lv_style_init(&s_style_sf_label_primary);
    lv_style_set_text_color(&s_style_sf_label_primary, lv_color_hex(COLOR_PRIMARY));
    lv_style_set_text_font(&s_style_sf_label_primary, &lv_font_montserrat_14);

    lv_style_init(&s_style_sf_label_secondary);
    lv_style_set_text_color(&s_style_sf_label_secondary, lv_color_hex(COLOR_SECONDARY));
    lv_style_set_text_font(&s_style_sf_label_secondary, &lv_font_montserrat_14);

    lv_style_init(&s_style_sf_label_ghosts);
    lv_style_set_text_color(&s_style_sf_label_ghosts, lv_color_hex(COLOR_GHOSTS));
    lv_style_set_text_font(&s_style_sf_label_ghosts, &lv_font_montserrat_14);

    lv_style_init(&s_style_sf_label_muted);
    lv_style_set_text_color(&s_style_sf_label_muted, lv_color_hex(COLOR_COMMON));
    lv_style_set_text_font(&s_style_sf_label_muted, &lv_font_montserrat_14);

    s_sf_styles_initialized = true;
}

// =============================================================================
// SCREEN DELETE CALLBACK
// =============================================================================

static void screen_delete_cb(lv_event_t *e)
{
    (void)e;
    ESP_LOGI(TAG, "SF Main screen deleted - resetting static pointers");
    s_header_cycles_label = NULL;
    s_header_ghosts_label = NULL;
    s_header_exploits_label = NULL;
    s_location_label = NULL;
    s_scan_status_label = NULL;
    s_signal_count_label = NULL;
    s_signal_activity_label = NULL;
    s_cps_label = NULL;
    s_antenna_icon = NULL;
    s_feed_list = NULL;
    s_feed_container = NULL;

    // Reset feed state
    s_feed_top_loaded = 0;
    s_feed_bottom_loaded = -1;
    s_feed_scroll_update_running = false;
}

// =============================================================================
// NAVIGATION BUTTON CALLBACKS (STUBS)
// =============================================================================

static void upgrades_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "UPGRADES button clicked");
        nav_goto(SCREEN_SF_UPGRADES, NULL);
    }
}

static void stats_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "STATS button clicked");
        nav_goto(SCREEN_SF_STATS, NULL);
    }
}

static void tiers_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "TIERS button clicked");
        nav_goto(SCREEN_SF_TIERS, NULL);
    }
}

// Prestige feature removed for now - will be added in later tier

// =============================================================================
// VIRTUAL SCROLLING - FEED MANAGEMENT
// =============================================================================

/**
 * Load a single feed item from data array
 * Optimized: Single label per entry to minimize objects and reduce hierarchy depth
 */
static lv_obj_t *load_feed_item(lv_obj_t *parent, int32_t index)
{
    if (index < 0 || index >= s_feed_count) {
        return NULL;
    }

    sf_feed_entry_t *entry = &s_feed_data[index];
    if (!entry->valid) {
        return NULL;
    }

    // Format reward
    char reward_text[16];
    format_number(reward_text, sizeof(reward_text), entry->cycles_reward);

    // Create single combined label directly on parent (no container)
    // Format: "★ DeviceName           +1.2K⟳"
    // Use fixed width formatting to align reward on right
    char entry_text[96];
    const char *symbol = get_rarity_symbol(entry->rarity);
    snprintf(entry_text, sizeof(entry_text), "%s %-20.20s +%s" LV_SYMBOL_REFRESH,
             symbol, entry->name, reward_text);

    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, entry_text);
    lv_obj_set_style_text_color(label, lv_color_hex(get_sf_rarity_color(entry->rarity)), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_width(label, lv_pct(100));

    return label;
}

/**
 * Update feed scroll - load/unload items based on scroll position
 */
static void update_feed_scroll(lv_obj_t *container)
{
    if (s_feed_scroll_update_running || s_feed_count == 0) return;
    s_feed_scroll_update_running = true;

    // Load items at bottom when near edge
    while (s_feed_bottom_loaded < (int32_t)s_feed_count - 1 &&
           lv_obj_get_scroll_bottom(container) < FEED_LOAD_THRESHOLD) {
        s_feed_bottom_loaded++;
        load_feed_item(s_feed_list, s_feed_bottom_loaded);
        lv_obj_update_layout(container);
    }

    // Load items at top when near edge
    while (s_feed_top_loaded > 0 &&
           lv_obj_get_scroll_top(container) < FEED_LOAD_THRESHOLD) {
        s_feed_top_loaded--;
        int32_t scroll_bottom_before = lv_obj_get_scroll_bottom(container);
        lv_obj_t *new_item = load_feed_item(s_feed_list, s_feed_top_loaded);
        if (new_item) {
            lv_obj_move_to_index(new_item, 0);
            lv_obj_update_layout(container);
            int32_t scroll_bottom_after = lv_obj_get_scroll_bottom(container);
            lv_obj_scroll_by(container, 0, scroll_bottom_before - scroll_bottom_after, LV_ANIM_OFF);
        }
    }

    // Unload items at bottom when far from viewport
    while (lv_obj_get_scroll_bottom(container) > FEED_UNLOAD_THRESHOLD &&
           s_feed_bottom_loaded > s_feed_top_loaded) {
        lv_obj_t *child = lv_obj_get_child(s_feed_list, -1);
        if (child) {
            lv_obj_delete(child);
            s_feed_bottom_loaded--;
            lv_obj_update_layout(container);
        } else {
            break;
        }
    }

    // Unload items at top when far from viewport
    while (lv_obj_get_scroll_top(container) > FEED_UNLOAD_THRESHOLD &&
           s_feed_top_loaded < s_feed_bottom_loaded) {
        int32_t scroll_bottom_before = lv_obj_get_scroll_bottom(container);
        lv_obj_t *child = lv_obj_get_child(s_feed_list, 0);
        if (child) {
            lv_obj_delete(child);
            s_feed_top_loaded++;
            lv_obj_update_layout(container);
            int32_t scroll_bottom_after = lv_obj_get_scroll_bottom(container);
            lv_obj_scroll_by(container, 0, scroll_bottom_before - scroll_bottom_after, LV_ANIM_OFF);
        } else {
            break;
        }
    }

    s_feed_scroll_update_running = false;
}

/**
 * Scroll event callback
 */
static void feed_scroll_event_cb(lv_event_t *e)
{
    lv_obj_t *container = lv_event_get_target(e);
    update_feed_scroll(container);
}

// =============================================================================
// SCREEN CREATION
// =============================================================================

lv_obj_t *create_sf_main_screen(void *data)
{
    (void)data;
    ESP_LOGI(TAG, "Creating Signal Farmer main screen");

    // Initialize styles (only once)
    init_sf_styles();

    // Reset dirty tracking so first update will refresh labels
    s_last_cycles = UINT64_MAX;
    s_last_ghosts = UINT64_MAX;
    s_last_exploits = UINT64_MAX;
    s_last_tier = UINT8_MAX;
    s_last_cps = -1.0f;

    // Create main screen
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &s_style_sf_screen_bg, 0);
    lv_obj_add_event_cb(screen, screen_delete_cb, LV_EVENT_DELETE, NULL);

    // =========================================================================
    // HEADER (50px) - Two rows: Location on top, Resources below
    // =========================================================================
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, LCD_WIDTH, HEADER_HEIGHT);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_add_style(header, &s_style_sf_panel, 0);
    lv_obj_set_style_pad_all(header, 4, 0);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    // Row 1: Location name (left side, top row)
    s_location_label = lv_label_create(header);
    // Get actual current tier name from state
    const sf_game_state_t *init_state = sf_state_get();
    if (init_state) {
        const sf_tier_def_t *tier_def = sf_tier_get_def(init_state->current_tier);
        if (tier_def) {
            ESP_LOGI(TAG, "Init: current_tier=%d, name=%s", init_state->current_tier, tier_def->name);
            lv_label_set_text(s_location_label, tier_def->name);
            // Also set s_last_tier so refresh won't update it again
            s_last_tier = init_state->current_tier;
        } else {
            ESP_LOGW(TAG, "Init: tier_def is NULL for tier %d", init_state->current_tier);
            lv_label_set_text(s_location_label, "THE SQUAT");
        }
    } else {
        ESP_LOGW(TAG, "Init: init_state is NULL");
        lv_label_set_text(s_location_label, "THE SQUAT");
    }
    lv_obj_add_style(s_location_label, &s_style_sf_label_primary, 0);
    lv_obj_set_pos(s_location_label, 4, 4);

    // Row 2: Resource counters (bottom row, right-aligned)
    // Ghosts - left side of resources row
    s_header_ghosts_label = lv_label_create(header);
    lv_label_set_text(s_header_ghosts_label, LV_SYMBOL_WIFI " 0");
    lv_obj_set_style_text_color(s_header_ghosts_label, lv_color_hex(COLOR_GHOSTS), 0);
    lv_obj_set_style_text_font(s_header_ghosts_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_header_ghosts_label, 4, 26);

    // Cycles counter - right side of resources row
    s_header_cycles_label = lv_label_create(header);
    lv_label_set_text(s_header_cycles_label, LV_SYMBOL_REFRESH " 0");
    lv_obj_set_style_text_color(s_header_cycles_label, lv_color_hex(COLOR_SECONDARY), 0);
    lv_obj_set_style_text_font(s_header_cycles_label, &lv_font_montserrat_14, 0);
    lv_obj_align(s_header_cycles_label, LV_ALIGN_TOP_RIGHT, -4, 26);

    // Exploits counter - hidden in header
    s_header_exploits_label = NULL;

    // =========================================================================
    // SCANNER AREA (75px) - Clean 2-Row Layout
    // Row 1: CPS (left) + activity (right)
    // Row 2: Signal stats
    // =========================================================================
    lv_obj_t *scanner_area = lv_obj_create(screen);
    lv_obj_set_size(scanner_area, LCD_WIDTH, SCANNER_HEIGHT);
    lv_obj_align(scanner_area, LV_ALIGN_TOP_MID, 0, HEADER_HEIGHT);
    lv_obj_set_style_bg_color(scanner_area, lv_color_hex(COLOR_UI_CHROME), 0);
    lv_obj_set_style_bg_opa(scanner_area, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scanner_area, 0, 0);
    lv_obj_set_style_radius(scanner_area, 0, 0);
    lv_obj_set_style_pad_all(scanner_area, 0, 0);
    lv_obj_clear_flag(scanner_area, LV_OBJ_FLAG_SCROLLABLE);

    // === ROW 1: CPS (Y: 6) ===
    s_cps_label = lv_label_create(scanner_area);
    lv_label_set_text(s_cps_label, "+0.0" LV_SYMBOL_REFRESH "/s");
    lv_obj_set_style_text_color(s_cps_label, lv_color_hex(COLOR_SECONDARY), 0);
    lv_obj_set_style_text_font(s_cps_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_cps_label, 8, 6);

    // Activity indicator (right side) - simple wave animation
    s_signal_activity_label = lv_label_create(scanner_area);
    lv_label_set_text(s_signal_activity_label, "   ");
    lv_obj_set_style_text_color(s_signal_activity_label, lv_color_hex(COLOR_PRIMARY), 0);
    lv_obj_set_style_text_font(s_signal_activity_label, &lv_font_montserrat_14, 0);
    lv_obj_align(s_signal_activity_label, LV_ALIGN_TOP_RIGHT, -8, 6);

    // === ROW 2: Signal stats (Y: 28) ===
    s_signal_count_label = lv_label_create(scanner_area);
    char metrics_buf[40];
    snprintf(metrics_buf, sizeof(metrics_buf), "%dsig  %ddB  cap:%lu",
             0, sf_get_rssi_threshold(), (unsigned long)sf_get_signal_capacity());
    lv_label_set_text(s_signal_count_label, metrics_buf);
    lv_obj_set_style_text_color(s_signal_count_label, lv_color_hex(COLOR_COMMON), 0);
    lv_obj_set_style_text_font(s_signal_count_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_signal_count_label, 8, 28);

    // === ROW 3: Drop count (Y: 50, only if drops > 0) ===
    s_mechanics_stats_label = lv_label_create(scanner_area);
    lv_label_set_text(s_mechanics_stats_label, "");
    lv_obj_set_style_text_color(s_mechanics_stats_label, lv_color_hex(0xff8800), 0);
    lv_obj_set_style_text_font(s_mechanics_stats_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_mechanics_stats_label, 8, 50);

    // Remove unused labels
    s_scan_status_label = NULL;
    s_antenna_icon = NULL;

    // =========================================================================
    // RECENT CATCH FEED (scrollable list with virtual scrolling)
    // =========================================================================
    s_feed_container = lv_obj_create(screen);
    lv_obj_set_size(s_feed_container, LCD_WIDTH, FEED_HEIGHT);
    lv_obj_align(s_feed_container, LV_ALIGN_TOP_MID, 0, HEADER_HEIGHT + SCANNER_HEIGHT);
    lv_obj_set_style_bg_color(s_feed_container, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_bg_opa(s_feed_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_feed_container, 0, 0);
    lv_obj_set_style_radius(s_feed_container, 4, 0);
    lv_obj_set_style_pad_all(s_feed_container, 4, 0);
    // Enable scrolling with virtual scroll - no scrollbar to reduce redraws
    lv_obj_set_scroll_dir(s_feed_container, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(s_feed_container, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(s_feed_container, feed_scroll_event_cb, LV_EVENT_SCROLL, NULL);

    // Feed list (items will be added dynamically) - transparent, no extra padding
    s_feed_list = lv_obj_create(s_feed_container);
    lv_obj_set_size(s_feed_list, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_align(s_feed_list, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_opa(s_feed_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_feed_list, 0, 0);
    lv_obj_set_style_pad_all(s_feed_list, 0, 0);
    lv_obj_set_flex_flow(s_feed_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_feed_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(s_feed_list, 2, 0);  // Small gap between items
    lv_obj_clear_flag(s_feed_list, LV_OBJ_FLAG_SCROLLABLE);

    // Load initial feed items (only visible count to minimize initial draw)
    int max_items = (s_feed_count < FEED_VISIBLE_ITEMS) ? s_feed_count : FEED_VISIBLE_ITEMS;
    for (int i = 0; i < max_items; i++) {
        load_feed_item(s_feed_list, i);
    }
    // Update scroll state to match loaded items
    s_feed_top_loaded = 0;
    s_feed_bottom_loaded = max_items - 1;

    // =========================================================================
    // NAVIGATION BAR (40px) - Bottom buttons
    // =========================================================================
    lv_obj_t *nav_bar = lv_obj_create(screen);
    lv_obj_set_size(nav_bar, LCD_WIDTH, NAV_BAR_HEIGHT);
    lv_obj_align(nav_bar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_style(nav_bar, &s_style_sf_panel, 0);
    lv_obj_set_style_pad_all(nav_bar, 3, 0);
    lv_obj_clear_flag(nav_bar, LV_OBJ_FLAG_SCROLLABLE);

    // Create 3 navigation buttons (wider, centered)
    const char *btn_labels[] = {"UPGR", "TIERS", "STATS"};
    void (*btn_callbacks[])(lv_event_t*) = {
        upgrades_btn_cb,
        tiers_btn_cb,
        stats_btn_cb
    };

    for (int i = 0; i < 3; i++) {
        lv_obj_t *btn = lv_button_create(nav_bar);
        lv_obj_set_size(btn, 72, 32);  // Wider buttons
        lv_obj_set_pos(btn, 6 + (i * 76), 2);
        lv_obj_add_style(btn, &s_style_sf_button, 0);
        lv_obj_add_event_cb(btn, btn_callbacks[i], LV_EVENT_CLICKED, NULL);

        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, btn_labels[i]);
        lv_obj_add_style(label, &s_style_sf_label_primary, 0);
        lv_obj_center(label);
    }

    ESP_LOGI(TAG, "Signal Farmer main screen created successfully");
    return screen;
}

void sf_ui_update(void)
{
    // Check if screen is currently active
    if (s_header_cycles_label == NULL) {
        return;
    }

    // Get current game state
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        return;
    }

    // Update location label ONLY if tier changed
    if (state->current_tier != s_last_tier) {
        s_last_tier = state->current_tier;
        const sf_tier_def_t *tier_def = sf_tier_get_def(state->current_tier);
        if (tier_def != NULL && s_location_label != NULL) {
            char location[32];
            snprintf(location, sizeof(location), "%s", tier_def->name);
            for (int i = 0; location[i]; i++) {
                if (location[i] >= 'a' && location[i] <= 'z') {
                    location[i] = location[i] - 'a' + 'A';
                }
            }
            lv_label_set_text(s_location_label, location);
        }
    }

    // Update resource counters ONLY if values changed
    char buf[32];

    // Cycles - only update if changed (right-aligned, needs realign after text change)
    if (state->resources.cycles != s_last_cycles) {
        s_last_cycles = state->resources.cycles;
        format_number(buf, sizeof(buf), state->resources.cycles);
        char cycles_text[48];
        snprintf(cycles_text, sizeof(cycles_text), LV_SYMBOL_REFRESH " %s", buf);
        lv_label_set_text(s_header_cycles_label, cycles_text);
        // Realign after text change since it's right-aligned
        lv_obj_align(s_header_cycles_label, LV_ALIGN_TOP_RIGHT, -4, 26);
    }

    // Ghosts - only update if changed
    if (state->resources.ghosts != s_last_ghosts) {
        s_last_ghosts = state->resources.ghosts;
        format_number(buf, sizeof(buf), state->resources.ghosts);
        char ghosts_text[48];
        snprintf(ghosts_text, sizeof(ghosts_text), LV_SYMBOL_WIFI " %s", buf);
        lv_label_set_text(s_header_ghosts_label, ghosts_text);
    }

    // Exploits - only update if label exists and changed
    if (s_header_exploits_label != NULL && state->resources.exploits != s_last_exploits) {
        s_last_exploits = state->resources.exploits;
        format_number(buf, sizeof(buf), state->resources.exploits);
        char exploits_text[48];
        snprintf(exploits_text, sizeof(exploits_text), LV_SYMBOL_WARNING " %s", buf);
        lv_label_set_text(s_header_exploits_label, exploits_text);
    }

    // Update CPS display - only if changed significantly (>0.1 difference)
    float cps = sf_get_cycles_per_second();
    if (s_cps_label != NULL && (s_last_cps < 0 || (cps - s_last_cps > 0.1f) || (s_last_cps - cps > 0.1f))) {
        s_last_cps = cps;
        sf_ui_set_cps(cps);
    }

    // Update combined metrics row: ")))> XXsig | -XXdB | X/s"
    if (s_signal_count_label != NULL) {
        static uint32_t s_last_signal_count = UINT32_MAX;
        static int8_t s_last_rssi = 0;
        static uint32_t s_last_capacity = 0;

        uint32_t signals_10s = sf_get_signals_in_window();
        int8_t rssi = sf_get_rssi_threshold();
        uint32_t capacity = sf_get_signal_capacity();

        // Update if any value changed
        if (signals_10s != s_last_signal_count || rssi != s_last_rssi || capacity != s_last_capacity) {
            s_last_signal_count = signals_10s;
            s_last_rssi = rssi;
            s_last_capacity = capacity;

            char metrics_text[40];
            snprintf(metrics_text, sizeof(metrics_text), "%lusig  %ddB  cap:%lu",
                     (unsigned long)signals_10s, rssi, (unsigned long)capacity);
            lv_label_set_text(s_signal_count_label, metrics_text);

            // Animate activity indicator on signal count change
            if (s_signal_activity_label != NULL) {
                static const char *activity_frames[] = {
                    ")))",
                    " ))",
                    "  )",
                    "   ",
                };
                s_activity_frame = (s_activity_frame + 1) % 4;
                lv_label_set_text(s_signal_activity_label, activity_frames[s_activity_frame]);
            }
        }
    }

    // Update drop warning (Row 3, only shown when drops > 0)
    if (s_mechanics_stats_label != NULL) {
        static uint32_t s_last_dropped = 0;

        sf_signal_stats_t sig_stats;
        sf_get_signal_stats(&sig_stats);

        if (sig_stats.total_dropped != s_last_dropped) {
            s_last_dropped = sig_stats.total_dropped;

            if (sig_stats.total_dropped > 0) {
                char warn_text[24];
                snprintf(warn_text, sizeof(warn_text), "dropped: %lu",
                         (unsigned long)sig_stats.total_dropped);
                lv_label_set_text(s_mechanics_stats_label, warn_text);
            } else {
                lv_label_set_text(s_mechanics_stats_label, "");
            }
        }
    }

    // Update feed if data changed (deferred from sf_ui_add_catch to avoid SPI conflicts)
    // Also throttle to max once every 2 seconds to reduce SPI traffic during burst catches
    uint32_t now_ms = esp_log_timestamp();
    if (s_feed_dirty && s_feed_container != NULL && s_feed_list != NULL &&
        (now_ms - s_last_feed_update_ms) >= FEED_UPDATE_THROTTLE_MS) {

        s_feed_dirty = false;
        s_last_feed_update_ms = now_ms;

        // Disable invalidation during batch update to prevent multiple partial redraws
        // This batches all changes into a single redraw, reducing SPI traffic
        lv_obj_t *screen = lv_screen_active();
        lv_display_t *disp = lv_obj_get_display(screen);
        lv_display_enable_invalidation(disp, false);

        // Clear all loaded items
        lv_obj_clean(s_feed_list);

        // Only load visible items (6) to minimize redraw area
        int max_items = (s_feed_count < FEED_VISIBLE_ITEMS) ? s_feed_count : FEED_VISIBLE_ITEMS;
        for (int i = 0; i < max_items; i++) {
            load_feed_item(s_feed_list, i);
        }
        // Update scroll state to match loaded items
        s_feed_top_loaded = 0;
        s_feed_bottom_loaded = max_items - 1;

        // Re-enable invalidation, scroll to top, and invalidate for single redraw
        lv_display_enable_invalidation(disp, true);
        lv_obj_scroll_to_y(s_feed_container, 0, LV_ANIM_OFF);
        lv_obj_invalidate(s_feed_container);
    }

    // DISABLED: Scan animation causes constant redraws
    // TODO: Re-enable once SPI/BLE coexistence is stable
    // if (s_scanning) {
    //     s_scan_animation_phase = (s_scan_animation_phase + 1) % 100;
    //     lv_bar_set_value(s_scan_progress_bar, s_scan_animation_phase, LV_ANIM_OFF);
    // }
}

void sf_ui_add_catch(const char *device_name, const sf_reward_t *reward)
{
    if (device_name == NULL || reward == NULL) {
        ESP_LOGE(TAG, "Cannot add catch: invalid parameters");
        return;
    }

    ESP_LOGI(TAG, "Adding catch to feed: %s (rarity=%d, +%lu cycles)",
             device_name, reward->rarity, (unsigned long)reward->cycles);

    // Shift existing entries down (circular buffer behavior)
    if (s_feed_count < MAX_FEED_ENTRIES) {
        // Buffer not full yet, just increment count
        s_feed_count++;
    }

    // Shift all entries down by one position
    for (int i = s_feed_count - 1; i > 0; i--) {
        s_feed_data[i] = s_feed_data[i - 1];
    }

    // Add new entry at position 0 (newest at top)
    sf_feed_entry_t *entry = &s_feed_data[0];
    strncpy(entry->name, device_name, sizeof(entry->name) - 1);
    entry->name[sizeof(entry->name) - 1] = '\0';
    entry->rarity = reward->rarity;
    entry->cycles_reward = reward->cycles;
    entry->timestamp = 0; // Could use real timestamp if needed
    entry->valid = true;

    // Mark feed as dirty - UI update will happen in sf_ui_update()
    // DO NOT trigger immediate LVGL operations here - causes SPI conflicts with BLE DMA
    s_feed_dirty = true;
}

void sf_ui_set_scanning(bool scanning)
{
    // Scanning status removed from UI - activity indicator shows this instead
    s_scanning = scanning;
}

void sf_ui_set_cps(float cps)
{
    if (s_cps_label == NULL) {
        return;
    }

    char cps_text[32];
    // Compact format for hero display
    if (cps >= 1000.0f) {
        snprintf(cps_text, sizeof(cps_text), "+%.1fK" LV_SYMBOL_REFRESH "/s", cps / 1000.0f);
    } else {
        snprintf(cps_text, sizeof(cps_text), "+%.1f" LV_SYMBOL_REFRESH "/s", cps);
    }
    lv_label_set_text(s_cps_label, cps_text);
}
