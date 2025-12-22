/**
 * List Screen Implementation
 *
 * Displays the scrollable list of discovered creatures with sorting options.
 * Extracted from screens.c as part of modularization.
 */

#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "creature_storage.h"
#include "audio.h"
#include "lvgl.h"
#include "esp_log.h"
#include <string.h>
#include <inttypes.h>

static const char *TAG = "screen_list";

/* Sort button label reference for updates */
static lv_obj_t *s_sort_button_label = NULL;

// =============================================================================
// Forward Declarations
// =============================================================================

static void populate_list_content(lv_obj_t *container);
static lv_obj_t *create_creature_entry(lv_obj_t *parent, const creature_record_t *creature, uint32_t index);
static void sort_button_event_cb(lv_event_t *e);
static void stats_button_event_cb(lv_event_t *e);
static void list_item_event_cb(lv_event_t *e);
static void list_item_delete_cb(lv_event_t *e);

// =============================================================================
// Navigation Refresh Function
// =============================================================================

/**
 * Refresh the list screen with updated creature data
 * Only has effect if currently on the list screen
 *
 * NOTE: This function must be in this file to avoid circular dependencies,
 * as it uses s_list_content and populate_list_content().
 */
void nav_refresh_list(void)
{
    if (nav_get_current_screen() != SCREEN_LIST || s_list_content == NULL) {
        ESP_LOGW(TAG, "Cannot refresh list - not on list screen or content is null");
        return;
    }

    ESP_LOGI(TAG, "Refreshing list screen");
    populate_list_content(s_list_content);

    // Also update the count in the header if possible
    // Note: The header is recreated each time, so this would require storing header label references
    // For now, the count will update on next screen navigation to list
}

// =============================================================================
// Screen Creation Function
// =============================================================================

/**
 * Create list screen
 */
lv_obj_t *create_list_screen(void *data)
{
    ESP_LOGI(TAG, "Creating list screen");

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_pad_all(screen, 0, 0);

    // Header bar
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, LCD_WIDTH, 40);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 8, 0);

    lv_obj_t *header_title = lv_label_create(header);
    lv_label_set_text(header_title, "BLE POKEDEX");
    lv_obj_set_style_text_color(header_title, lv_color_white(), 0);
    lv_obj_set_style_text_font(header_title, &lv_font_montserrat_14, 0);
    lv_obj_align(header_title, LV_ALIGN_LEFT_MID, 0, 0);

    // Collection count with circle icon
    uint32_t count = creature_storage_count();
    char count_str[16];
    snprintf(count_str, sizeof(count_str), LV_SYMBOL_BULLET " %03" PRIu32, count);

    lv_obj_t *count_label = lv_label_create(header);
    lv_label_set_text(count_label, count_str);
    lv_obj_set_style_text_color(count_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(count_label, &lv_font_montserrat_14, 0);
    lv_obj_align(count_label, LV_ALIGN_RIGHT_MID, 0, 0);

    // Scrollable content area
    lv_obj_t *content = lv_obj_create(screen);
    lv_obj_set_size(content, LCD_WIDTH, LCD_HEIGHT - 80);  // Leave room for header and footer
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_set_style_bg_color(content, lv_color_black(), 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_radius(content, 0, 0);
    lv_obj_set_style_pad_all(content, 0, 0);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(content, LV_SCROLLBAR_MODE_AUTO);

    // Store reference for refresh
    s_list_content = content;

    // Populate with creatures
    populate_list_content(content);

    // Footer with buttons
    lv_obj_t *footer = lv_obj_create(screen);
    lv_obj_set_size(footer, LCD_WIDTH, 40);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(footer, lv_color_hex(0x333333), 0);
    lv_obj_set_style_border_width(footer, 0, 0);
    lv_obj_set_style_radius(footer, 0, 0);
    lv_obj_set_style_pad_all(footer, 5, 0);
    lv_obj_set_flex_flow(footer, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(footer, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // Scanning indicator
    lv_obj_t *scan_label = lv_label_create(footer);
    lv_label_set_text(scan_label, LV_SYMBOL_REFRESH " SCANNING...");
    lv_obj_set_style_text_color(scan_label, lv_color_hex(0x4CAF50), 0);
    lv_obj_set_style_text_font(scan_label, &lv_font_montserrat_14, 0);

    // Stats button
    lv_obj_t *stats_btn = lv_button_create(footer);
    lv_obj_set_size(stats_btn, 70, 30);
    lv_obj_set_style_bg_color(stats_btn, lv_color_hex(0x1976D2), 0);
    lv_obj_add_event_cb(stats_btn, stats_button_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *stats_label = lv_label_create(stats_btn);
    lv_label_set_text(stats_label, "STATS");
    lv_obj_set_style_text_font(stats_label, &lv_font_montserrat_14, 0);
    lv_obj_center(stats_label);

    // Sort button
    lv_obj_t *sort_btn = lv_button_create(footer);
    lv_obj_set_size(sort_btn, 70, 30);
    lv_obj_set_style_bg_color(sort_btn, lv_color_hex(0x1976D2), 0);
    lv_obj_add_event_cb(sort_btn, sort_button_event_cb, LV_EVENT_CLICKED, NULL);

    s_sort_button_label = lv_label_create(sort_btn);
    // Set initial label based on current sort mode
    const char *sort_text = "SORT";
    switch (s_current_sort_mode) {
        case SORT_RECENT: sort_text = LV_SYMBOL_DOWN "DATE"; break;
        case SORT_RARITY: sort_text = LV_SYMBOL_DOWN "RARE"; break;
        case SORT_NAME: sort_text = LV_SYMBOL_DOWN "NAME"; break;
        case SORT_SIGHTINGS: sort_text = LV_SYMBOL_DOWN "SEEN"; break;
        default: sort_text = "SORT"; break;
    }
    lv_label_set_text(s_sort_button_label, sort_text);
    lv_obj_set_style_text_font(s_sort_button_label, &lv_font_montserrat_14, 0);
    lv_obj_center(s_sort_button_label);

    return screen;
}

// =============================================================================
// Helper Functions
// =============================================================================

/**
 * Populate list content with creature entries
 */
static void populate_list_content(lv_obj_t *container)
{
    // Clear any existing children
    lv_obj_clean(container);

    uint32_t count = creature_storage_count();

    if (count == 0) {
        // Show placeholder when no creatures
        lv_obj_t *placeholder = lv_label_create(container);
        lv_label_set_text(placeholder, "No creatures discovered yet.\n\nStart scanning!");
        lv_obj_set_style_text_color(placeholder, lv_color_hex(0x666666), 0);
        lv_obj_set_style_text_align(placeholder, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(placeholder, &lv_font_montserrat_14, 0);
        lv_obj_center(placeholder);
        return;
    }

    // Create flex layout for vertical list
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(container, 4, 0);
    lv_obj_set_style_pad_row(container, 2, 0);

    // Get creatures from storage using current sort mode
    #define MAX_DISPLAY_CREATURES 50
    creature_record_t creatures[MAX_DISPLAY_CREATURES];
    uint32_t retrieved = creature_storage_get_page(creatures, MAX_DISPLAY_CREATURES, 0, s_current_sort_mode);

    ESP_LOGI(TAG, "Displaying %" PRIu32 " creatures (sort mode: %d)", retrieved, s_current_sort_mode);

    // Create entry for each creature
    for (uint32_t i = 0; i < retrieved; i++) {
        create_creature_entry(container, &creatures[i], creature_storage_get_index(creatures[i].hash));
    }
}

/**
 * Create a single creature entry row
 */
static lv_obj_t *create_creature_entry(lv_obj_t *parent, const creature_record_t *creature, uint32_t index)
{
    // Entry container (card-like)
    lv_obj_t *entry = lv_obj_create(parent);
    lv_obj_set_size(entry, LCD_WIDTH - 8, 70);
    lv_obj_set_style_bg_color(entry, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(entry, 1, 0);
    lv_obj_set_style_border_color(entry, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(entry, 4, 0);
    lv_obj_set_style_pad_all(entry, 6, 0);
    lv_obj_add_flag(entry, LV_OBJ_FLAG_CLICKABLE);

    // Store creature hash in user_data for click handler
    // Allocate memory for hash and store pointer
    uint8_t *hash_copy = lv_malloc(8);
    if (hash_copy) {
        memcpy(hash_copy, creature->hash, 8);
        lv_obj_set_user_data(entry, hash_copy);
    }
    lv_obj_add_event_cb(entry, list_item_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(entry, list_item_delete_cb, LV_EVENT_DELETE, NULL);

    // Row 1: ID and Rarity
    lv_obj_t *row1 = lv_obj_create(entry);
    lv_obj_set_size(row1, LCD_WIDTH - 24, 20);
    lv_obj_align(row1, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_opa(row1, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row1, 0, 0);
    lv_obj_set_style_pad_all(row1, 0, 0);

    // ID label (#001, #002, etc.)
    char id_str[8];
    snprintf(id_str, sizeof(id_str), "#%03" PRIu32, index);
    lv_obj_t *id_label = lv_label_create(row1);
    lv_label_set_text(id_label, id_str);
    lv_obj_set_style_text_color(id_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(id_label, &lv_font_montserrat_14, 0);
    lv_obj_align(id_label, LV_ALIGN_LEFT_MID, 0, 0);

    // Rarity stars (★★★☆☆)
    char stars_str[32];
    int filled = creature->rarity;
    int empty = 5 - filled;
    snprintf(stars_str, sizeof(stars_str), "%.*s%.*s", filled, "★★★★★", empty, "☆☆☆☆☆");

    lv_obj_t *stars_label = lv_label_create(row1);
    lv_label_set_text(stars_label, stars_str);
    lv_obj_set_style_text_color(stars_label, lv_color_hex(get_rarity_color_hex(creature->rarity)), 0);
    lv_obj_set_style_text_font(stars_label, &lv_font_montserrat_14, 0);
    lv_obj_align(stars_label, LV_ALIGN_RIGHT_MID, 0, 0);

    // Row 2: Name
    lv_obj_t *name_label = lv_label_create(entry);
    lv_label_set_text(name_label, creature->name);
    lv_obj_set_style_text_color(name_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(name_label, &lv_font_montserrat_14, 0);
    lv_obj_align(name_label, LV_ALIGN_TOP_LEFT, 0, 22);
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(name_label, LCD_WIDTH - 24);

    // Row 3: Manufacturer · Type · RSSI
    char info_str[128];
    snprintf(info_str, sizeof(info_str), "%s · %s        %d dBm",
             creature->manufacturer, creature->type, creature->rssi_best);

    lv_obj_t *info_label = lv_label_create(entry);
    lv_label_set_text(info_label, info_str);
    lv_obj_set_style_text_color(info_label, lv_color_hex(0x888888), 0);
    lv_obj_set_style_text_font(info_label, &lv_font_montserrat_14, 0);
    lv_obj_align(info_label, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    return entry;
}

// =============================================================================
// Event Handlers
// =============================================================================

/**
 * Stats button event handler
 */
static void stats_button_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        nav_goto(SCREEN_STATS, NULL);
    }
}

/**
 * Sort button event handler
 */
static void sort_button_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        // Cycle through sort modes
        switch (s_current_sort_mode) {
            case SORT_RECENT:
                s_current_sort_mode = SORT_RARITY;
                break;
            case SORT_RARITY:
                s_current_sort_mode = SORT_NAME;
                break;
            case SORT_NAME:
                s_current_sort_mode = SORT_SIGHTINGS;
                break;
            case SORT_SIGHTINGS:
                s_current_sort_mode = SORT_RECENT;
                break;
            default:
                s_current_sort_mode = SORT_RECENT;
                break;
        }

        ESP_LOGI(TAG, "Sort button clicked - new mode: %d", s_current_sort_mode);

        // Update button label
        if (s_sort_button_label) {
            const char *sort_text = "SORT";
            switch (s_current_sort_mode) {
                case SORT_RECENT: sort_text = LV_SYMBOL_DOWN "DATE"; break;
                case SORT_RARITY: sort_text = LV_SYMBOL_DOWN "RARE"; break;
                case SORT_NAME: sort_text = LV_SYMBOL_DOWN "NAME"; break;
                case SORT_SIGHTINGS: sort_text = LV_SYMBOL_DOWN "SEEN"; break;
                default: sort_text = "SORT"; break;
            }
            lv_label_set_text(s_sort_button_label, sort_text);
        }

        // Refresh the list with new sort order
        nav_refresh_list();
    }
}

/**
 * List item event handler
 */
static void list_item_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        lv_obj_t *obj = lv_event_get_target(e);

        // Extract creature hash from user_data
        uint8_t *hash_ptr = (uint8_t *)lv_obj_get_user_data(obj);
        if (hash_ptr) {
            memcpy(s_selected_creature_hash, hash_ptr, 8);

            ESP_LOGI(TAG, "List item clicked - hash: %02X%02X%02X%02X%02X%02X%02X%02X",
                     s_selected_creature_hash[0], s_selected_creature_hash[1],
                     s_selected_creature_hash[2], s_selected_creature_hash[3],
                     s_selected_creature_hash[4], s_selected_creature_hash[5],
                     s_selected_creature_hash[6], s_selected_creature_hash[7]);

            // Navigate to detail screen with creature hash
            nav_goto(SCREEN_DETAIL, s_selected_creature_hash);
        }
    }
}

/**
 * List item delete event handler - free allocated user_data
 */
static void list_item_delete_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target(e);
    uint8_t *hash_ptr = (uint8_t *)lv_obj_get_user_data(obj);
    if (hash_ptr) {
        lv_free(hash_ptr);
        lv_obj_set_user_data(obj, NULL);
    }
}
