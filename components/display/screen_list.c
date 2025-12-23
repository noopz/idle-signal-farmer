/**
 * List Screen Implementation - Virtual Scrolling
 *
 * Displays a scrollable list of discovered creatures using virtual scrolling.
 * Only visible items + small buffer are created, items are recycled on scroll.
 */

#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "creature_storage.h"
#include "audio.h"
#include "lvgl.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <inttypes.h>

static const char *TAG = "screen_list";

// Simple text rating display
static const char *RATING_STRINGS[] = {
    "0 Star",
    "1 Star",
    "2 Star",
    "3 Star",
    "4 Star",
    "5 Star",
};

// =============================================================================
// Constants
// =============================================================================

#define ENTRY_HEIGHT 70       // Height of each creature entry
#define LOAD_THRESHOLD 200    // Load more when within this many pixels of edge
#define UNLOAD_THRESHOLD 400  // Unload when further than this from viewport
#define MAX_CACHED_CREATURES 500  // Maximum creatures to cache

// =============================================================================
// Virtual Scroll State
// =============================================================================

static int32_t s_top_loaded_idx = 0;     // Top-most loaded creature index (in list)
static int32_t s_bottom_loaded_idx = -1; // Bottom-most loaded creature index
static uint32_t s_total_creatures = 0;   // Total count of creatures
static bool s_scroll_update_running = false;
static lv_obj_t *s_scroll_container = NULL;

// Cached creature data - loaded once when screen opens
typedef struct {
    uint8_t hash[8];
    char name[32];
    char manufacturer[20];
    char type[20];
    int8_t rssi;
    uint8_t rarity;
    uint32_t storage_index;
} cached_creature_t;

static cached_creature_t *s_creature_cache = NULL;
static uint32_t s_cache_count = 0;

// =============================================================================
// Sort button state
// =============================================================================

static lv_obj_t *s_sort_button_label = NULL;

// =============================================================================
// Pre-allocated Styles
// =============================================================================

static bool s_styles_initialized = false;

static lv_style_t s_style_screen_bg;
static lv_style_t s_style_header;
static lv_style_t s_style_content;
static lv_style_t s_style_footer;
static lv_style_t s_style_entry;
static lv_style_t s_style_entry_row;
static lv_style_t s_style_text_white;
static lv_style_t s_style_text_gray;
static lv_style_t s_style_text_muted;
static lv_style_t s_style_text_green;
static lv_style_t s_style_button;

static void init_styles(void)
{
    if (s_styles_initialized) return;

    ESP_LOGI(TAG, "Initializing styles");

    lv_style_init(&s_style_screen_bg);
    lv_style_set_bg_color(&s_style_screen_bg, lv_color_black());
    lv_style_set_pad_all(&s_style_screen_bg, 0);

    lv_style_init(&s_style_header);
    lv_style_set_bg_color(&s_style_header, lv_color_hex(0x1976D2));
    lv_style_set_border_width(&s_style_header, 0);
    lv_style_set_radius(&s_style_header, 0);
    lv_style_set_pad_all(&s_style_header, 8);

    lv_style_init(&s_style_content);
    lv_style_set_bg_color(&s_style_content, lv_color_black());
    lv_style_set_border_width(&s_style_content, 0);
    lv_style_set_radius(&s_style_content, 0);
    lv_style_set_pad_all(&s_style_content, 4);
    lv_style_set_pad_row(&s_style_content, 4);

    lv_style_init(&s_style_footer);
    lv_style_set_bg_color(&s_style_footer, lv_color_hex(0x333333));
    lv_style_set_border_width(&s_style_footer, 0);
    lv_style_set_radius(&s_style_footer, 0);
    lv_style_set_pad_all(&s_style_footer, 5);

    lv_style_init(&s_style_entry);
    lv_style_set_bg_color(&s_style_entry, lv_color_hex(0x1A1A1A));
    lv_style_set_border_width(&s_style_entry, 1);
    lv_style_set_border_color(&s_style_entry, lv_color_hex(0x333333));
    lv_style_set_radius(&s_style_entry, 4);
    lv_style_set_pad_all(&s_style_entry, 6);

    lv_style_init(&s_style_entry_row);
    lv_style_set_bg_opa(&s_style_entry_row, LV_OPA_TRANSP);
    lv_style_set_border_width(&s_style_entry_row, 0);
    lv_style_set_pad_all(&s_style_entry_row, 0);

    lv_style_init(&s_style_text_white);
    lv_style_set_text_color(&s_style_text_white, lv_color_white());
    lv_style_set_text_font(&s_style_text_white, &lv_font_montserrat_14);

    lv_style_init(&s_style_text_gray);
    lv_style_set_text_color(&s_style_text_gray, lv_color_hex(0xAAAAAA));
    lv_style_set_text_font(&s_style_text_gray, &lv_font_montserrat_14);

    lv_style_init(&s_style_text_muted);
    lv_style_set_text_color(&s_style_text_muted, lv_color_hex(0x888888));
    lv_style_set_text_font(&s_style_text_muted, &lv_font_montserrat_14);

    lv_style_init(&s_style_text_green);
    lv_style_set_text_color(&s_style_text_green, lv_color_hex(0x4CAF50));
    lv_style_set_text_font(&s_style_text_green, &lv_font_montserrat_14);

    lv_style_init(&s_style_button);
    lv_style_set_bg_color(&s_style_button, lv_color_hex(0x1976D2));

    s_styles_initialized = true;
}

// =============================================================================
// Forward Declarations
// =============================================================================

static void load_creature_cache(void);
static void free_creature_cache(void);
static lv_obj_t *load_creature_item(lv_obj_t *parent, int32_t index);
static void update_scroll(lv_obj_t *container);
static void scroll_event_cb(lv_event_t *e);
static void list_item_click_cb(lv_event_t *e);
static void stats_button_event_cb(lv_event_t *e);
static void sort_button_event_cb(lv_event_t *e);
static void screen_delete_cb(lv_event_t *e);

// =============================================================================
// Rarity Color Helper
// =============================================================================

static uint32_t get_rarity_color(uint8_t rarity)
{
    switch (rarity) {
        case 1: return 0xAAAAAA;  // Gray - Common
        case 2: return 0x4CAF50;  // Green - Uncommon
        case 3: return 0x2196F3;  // Blue - Rare
        case 4: return 0x9C27B0;  // Purple - Epic
        case 5: return 0xFFD700;  // Gold - Legendary
        default: return 0xFFFFFF;
    }
}

// =============================================================================
// Cache Management
// =============================================================================

static void load_creature_cache(void)
{
    // Free any existing cache
    free_creature_cache();

    s_total_creatures = creature_storage_count();
    if (s_total_creatures == 0) {
        s_cache_count = 0;
        return;
    }

    // Limit cache size
    uint32_t cache_size = s_total_creatures;
    if (cache_size > MAX_CACHED_CREATURES) {
        cache_size = MAX_CACHED_CREATURES;
    }

    // Allocate cache using system heap (not LVGL's limited pool)
    s_creature_cache = heap_caps_malloc(cache_size * sizeof(cached_creature_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_creature_cache) {
        // Fallback to internal RAM
        s_creature_cache = heap_caps_malloc(cache_size * sizeof(cached_creature_t), MALLOC_CAP_8BIT);
    }

    if (!s_creature_cache) {
        ESP_LOGE(TAG, "Failed to allocate creature cache");
        s_cache_count = 0;
        return;
    }

    // Load creatures from storage
    creature_record_t *records = heap_caps_malloc(cache_size * sizeof(creature_record_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!records) {
        records = heap_caps_malloc(cache_size * sizeof(creature_record_t), MALLOC_CAP_8BIT);
    }

    if (!records) {
        ESP_LOGE(TAG, "Failed to allocate temp records");
        free_creature_cache();
        return;
    }

    uint32_t retrieved = creature_storage_get_page(records, cache_size, 0, s_current_sort_mode);

    // Copy to cache
    for (uint32_t i = 0; i < retrieved; i++) {
        memcpy(s_creature_cache[i].hash, records[i].hash, 8);
        strncpy(s_creature_cache[i].name, records[i].name, sizeof(s_creature_cache[i].name) - 1);
        s_creature_cache[i].name[sizeof(s_creature_cache[i].name) - 1] = '\0';
        strncpy(s_creature_cache[i].manufacturer, records[i].manufacturer, sizeof(s_creature_cache[i].manufacturer) - 1);
        s_creature_cache[i].manufacturer[sizeof(s_creature_cache[i].manufacturer) - 1] = '\0';
        strncpy(s_creature_cache[i].type, records[i].type, sizeof(s_creature_cache[i].type) - 1);
        s_creature_cache[i].type[sizeof(s_creature_cache[i].type) - 1] = '\0';
        s_creature_cache[i].rssi = records[i].rssi_best;
        s_creature_cache[i].rarity = records[i].rarity;
        s_creature_cache[i].storage_index = creature_storage_get_index(records[i].hash);
    }

    heap_caps_free(records);
    s_cache_count = retrieved;

    ESP_LOGI(TAG, "Cached %" PRIu32 " creatures", s_cache_count);
}

static void free_creature_cache(void)
{
    if (s_creature_cache) {
        heap_caps_free(s_creature_cache);
        s_creature_cache = NULL;
    }
    s_cache_count = 0;
}

// =============================================================================
// Virtual Scroll Item Loading
// =============================================================================

/**
 * Create a single creature entry for the given cache index
 */
static lv_obj_t *load_creature_item(lv_obj_t *parent, int32_t index)
{
    if (index < 0 || (uint32_t)index >= s_cache_count) {
        return NULL;
    }

    cached_creature_t *c = &s_creature_cache[index];

    // Entry container
    lv_obj_t *entry = lv_obj_create(parent);
    lv_obj_set_size(entry, LCD_WIDTH - 16, ENTRY_HEIGHT);
    lv_obj_add_style(entry, &s_style_entry, 0);
    lv_obj_add_flag(entry, LV_OBJ_FLAG_CLICKABLE);

    // Store cache index in user_data for click handler
    lv_obj_set_user_data(entry, (void *)(intptr_t)index);
    lv_obj_add_event_cb(entry, list_item_click_cb, LV_EVENT_CLICKED, NULL);

    // Row 1: ID and rarity stars
    lv_obj_t *row1 = lv_obj_create(entry);
    lv_obj_set_size(row1, LCD_WIDTH - 36, 18);
    lv_obj_align(row1, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_add_style(row1, &s_style_entry_row, 0);

    char id_str[8];
    snprintf(id_str, sizeof(id_str), "#%03" PRIu32, c->storage_index);
    lv_obj_t *id_label = lv_label_create(row1);
    lv_label_set_text(id_label, id_str);
    lv_obj_add_style(id_label, &s_style_text_gray, 0);
    lv_obj_align(id_label, LV_ALIGN_LEFT_MID, 0, 0);

    // Rarity display using bullet symbols
    int rating = c->rarity > 5 ? 5 : c->rarity;
    if (rating < 0) rating = 0;

    lv_obj_t *stars_label = lv_label_create(row1);
    lv_label_set_text(stars_label, RATING_STRINGS[rating]);
    lv_obj_set_style_text_color(stars_label, lv_color_hex(get_rarity_color(c->rarity)), 0);
    lv_obj_set_style_text_font(stars_label, &lv_font_montserrat_14, 0);
    lv_obj_align(stars_label, LV_ALIGN_RIGHT_MID, 0, 0);

    // Row 2: Name
    lv_obj_t *name_label = lv_label_create(entry);
    lv_label_set_text(name_label, c->name[0] ? c->name : "(unnamed)");
    lv_obj_add_style(name_label, &s_style_text_white, 0);
    lv_obj_align(name_label, LV_ALIGN_TOP_LEFT, 0, 20);
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(name_label, LCD_WIDTH - 36);

    // Row 3: Info
    char info[64];
    snprintf(info, sizeof(info), "%s | %s | %d dBm", c->manufacturer, c->type, c->rssi);
    lv_obj_t *info_label = lv_label_create(entry);
    lv_label_set_text(info_label, info);
    lv_obj_add_style(info_label, &s_style_text_muted, 0);
    lv_obj_align(info_label, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    return entry;
}

// =============================================================================
// Virtual Scroll Logic
// =============================================================================

static void update_scroll(lv_obj_t *container)
{
    if (s_scroll_update_running || s_cache_count == 0) return;
    s_scroll_update_running = true;

    // Load items at bottom when near edge
    while (s_bottom_loaded_idx < (int32_t)s_cache_count - 1 &&
           lv_obj_get_scroll_bottom(container) < LOAD_THRESHOLD) {
        s_bottom_loaded_idx++;
        load_creature_item(container, s_bottom_loaded_idx);
        lv_obj_update_layout(container);
    }

    // Load items at top when near edge
    while (s_top_loaded_idx > 0 &&
           lv_obj_get_scroll_top(container) < LOAD_THRESHOLD) {
        s_top_loaded_idx--;
        int32_t scroll_bottom_before = lv_obj_get_scroll_bottom(container);
        lv_obj_t *new_item = load_creature_item(container, s_top_loaded_idx);
        if (new_item) {
            lv_obj_move_to_index(new_item, 0);
            lv_obj_update_layout(container);
            int32_t scroll_bottom_after = lv_obj_get_scroll_bottom(container);
            lv_obj_scroll_by(container, 0, scroll_bottom_before - scroll_bottom_after, LV_ANIM_OFF);
        }
    }

    // Unload items at bottom when far from viewport
    while (lv_obj_get_scroll_bottom(container) > UNLOAD_THRESHOLD &&
           s_bottom_loaded_idx > s_top_loaded_idx) {
        lv_obj_t *child = lv_obj_get_child(container, -1);
        if (child) {
            lv_obj_delete(child);
            s_bottom_loaded_idx--;
            lv_obj_update_layout(container);
        } else {
            break;
        }
    }

    // Unload items at top when far from viewport
    while (lv_obj_get_scroll_top(container) > UNLOAD_THRESHOLD &&
           s_top_loaded_idx < s_bottom_loaded_idx) {
        int32_t scroll_bottom_before = lv_obj_get_scroll_bottom(container);
        lv_obj_t *child = lv_obj_get_child(container, 0);
        if (child) {
            lv_obj_delete(child);
            s_top_loaded_idx++;
            lv_obj_update_layout(container);
            int32_t scroll_bottom_after = lv_obj_get_scroll_bottom(container);
            lv_obj_scroll_by(container, 0, scroll_bottom_before - scroll_bottom_after, LV_ANIM_OFF);
        } else {
            break;
        }
    }

    s_scroll_update_running = false;
}

static void scroll_event_cb(lv_event_t *e)
{
    lv_obj_t *container = lv_event_get_target_obj(e);
    update_scroll(container);
}

// =============================================================================
// Event Handlers
// =============================================================================

static void list_item_click_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target_obj(e);
    int32_t index = (int32_t)(intptr_t)lv_obj_get_user_data(obj);

    if (index >= 0 && (uint32_t)index < s_cache_count) {
        memcpy(s_selected_creature_hash, s_creature_cache[index].hash, 8);

        ESP_LOGI(TAG, "List item clicked - index: %" PRId32, index);
        nav_goto(SCREEN_DETAIL, s_selected_creature_hash);
    }
}

static void stats_button_event_cb(lv_event_t *e)
{
    (void)e;
    nav_goto(SCREEN_STATS, NULL);
}

static void sort_button_event_cb(lv_event_t *e)
{
    (void)e;

    // Cycle sort mode
    switch (s_current_sort_mode) {
        case SORT_RECENT: s_current_sort_mode = SORT_RARITY; break;
        case SORT_RARITY: s_current_sort_mode = SORT_NAME; break;
        case SORT_NAME: s_current_sort_mode = SORT_SIGHTINGS; break;
        case SORT_SIGHTINGS: s_current_sort_mode = SORT_RECENT; break;
        default: s_current_sort_mode = SORT_RECENT; break;
    }

    ESP_LOGI(TAG, "Sort changed to mode: %d", s_current_sort_mode);

    // Update button label
    if (s_sort_button_label) {
        const char *text = "SORT";
        switch (s_current_sort_mode) {
            case SORT_RECENT: text = LV_SYMBOL_DOWN " DATE"; break;
            case SORT_RARITY: text = LV_SYMBOL_DOWN " RARE"; break;
            case SORT_NAME: text = LV_SYMBOL_DOWN " NAME"; break;
            case SORT_SIGHTINGS: text = LV_SYMBOL_DOWN " SEEN"; break;
        }
        lv_label_set_text(s_sort_button_label, text);
    }

    // Reload with new sort
    load_creature_cache();

    // Clear and repopulate container
    if (s_scroll_container) {
        lv_obj_clean(s_scroll_container);
        s_top_loaded_idx = 0;
        s_bottom_loaded_idx = -1;

        // Load initial items
        if (s_cache_count > 0) {
            s_bottom_loaded_idx = 0;
            load_creature_item(s_scroll_container, 0);
            lv_obj_update_layout(s_scroll_container);
            update_scroll(s_scroll_container);
        }
    }
}

static void screen_delete_cb(lv_event_t *e)
{
    (void)e;
    ESP_LOGI(TAG, "List screen deleted - freeing cache");
    free_creature_cache();
    s_scroll_container = NULL;
    s_list_content = NULL;
}

// =============================================================================
// Screen Creation
// =============================================================================

lv_obj_t *create_list_screen(void *data)
{
    (void)data;
    ESP_LOGI(TAG, "Creating list screen");

    init_styles();

    // Load creature cache from storage
    load_creature_cache();

    // Reset scroll state
    s_top_loaded_idx = 0;
    s_bottom_loaded_idx = -1;

    // Screen
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &s_style_screen_bg, 0);
    lv_obj_add_event_cb(screen, screen_delete_cb, LV_EVENT_DELETE, NULL);

    // Header
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, LCD_WIDTH, 40);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_add_style(header, &s_style_header, 0);

    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "BLE POKEDEX");
    lv_obj_add_style(title, &s_style_text_white, 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 0, 0);

    char count_str[16];
    snprintf(count_str, sizeof(count_str), LV_SYMBOL_BULLET " %03" PRIu32, s_cache_count);
    lv_obj_t *count_label = lv_label_create(header);
    lv_label_set_text(count_label, count_str);
    lv_obj_add_style(count_label, &s_style_text_white, 0);
    lv_obj_align(count_label, LV_ALIGN_RIGHT_MID, 0, 0);

    // Content area (virtual scrolling container)
    lv_obj_t *content = lv_obj_create(screen);
    lv_obj_set_size(content, LCD_WIDTH, LCD_HEIGHT - 80);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_add_style(content, &s_style_content, 0);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(content, LV_SCROLLBAR_MODE_AUTO);

    s_scroll_container = content;
    s_list_content = content;

    if (s_cache_count == 0) {
        // Empty state
        lv_obj_t *placeholder = lv_label_create(content);
        lv_label_set_text(placeholder, "No creatures discovered yet.\n\nStart scanning!");
        lv_obj_add_style(placeholder, &s_style_text_muted, 0);
        lv_obj_set_style_text_align(placeholder, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(placeholder);
    } else {
        // Load first item and trigger scroll update to fill visible area
        s_bottom_loaded_idx = 0;
        load_creature_item(content, 0);
        lv_obj_update_layout(content);
        update_scroll(content);

        // Register scroll callback for virtual scrolling
        lv_obj_add_event_cb(content, scroll_event_cb, LV_EVENT_SCROLL, NULL);
    }

    // Footer
    lv_obj_t *footer = lv_obj_create(screen);
    lv_obj_set_size(footer, LCD_WIDTH, 40);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_style(footer, &s_style_footer, 0);
    lv_obj_set_flex_flow(footer, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(footer, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *scan_label = lv_label_create(footer);
    lv_label_set_text(scan_label, LV_SYMBOL_REFRESH " SCANNING...");
    lv_obj_add_style(scan_label, &s_style_text_green, 0);

    lv_obj_t *stats_btn = lv_button_create(footer);
    lv_obj_set_size(stats_btn, 70, 30);
    lv_obj_add_style(stats_btn, &s_style_button, 0);
    lv_obj_add_event_cb(stats_btn, stats_button_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *stats_label = lv_label_create(stats_btn);
    lv_label_set_text(stats_label, "STATS");
    lv_obj_add_style(stats_label, &s_style_text_white, 0);
    lv_obj_center(stats_label);

    lv_obj_t *sort_btn = lv_button_create(footer);
    lv_obj_set_size(sort_btn, 70, 30);
    lv_obj_add_style(sort_btn, &s_style_button, 0);
    lv_obj_add_event_cb(sort_btn, sort_button_event_cb, LV_EVENT_CLICKED, NULL);

    s_sort_button_label = lv_label_create(sort_btn);
    const char *sort_text = "SORT";
    switch (s_current_sort_mode) {
        case SORT_RECENT: sort_text = LV_SYMBOL_DOWN " DATE"; break;
        case SORT_RARITY: sort_text = LV_SYMBOL_DOWN " RARE"; break;
        case SORT_NAME: sort_text = LV_SYMBOL_DOWN " NAME"; break;
        case SORT_SIGHTINGS: sort_text = LV_SYMBOL_DOWN " SEEN"; break;
    }
    lv_label_set_text(s_sort_button_label, sort_text);
    lv_obj_add_style(s_sort_button_label, &s_style_text_white, 0);
    lv_obj_center(s_sort_button_label);

    ESP_LOGI(TAG, "List screen created with virtual scrolling (%" PRIu32 " creatures)", s_cache_count);

    return screen;
}

// =============================================================================
// Navigation Refresh
// =============================================================================

void nav_refresh_list(void)
{
    if (nav_get_current_screen() != SCREEN_LIST || s_scroll_container == NULL) {
        return;
    }

    ESP_LOGI(TAG, "Refreshing list");

    // Reload cache
    load_creature_cache();

    // Clear and repopulate
    lv_obj_clean(s_scroll_container);
    s_top_loaded_idx = 0;
    s_bottom_loaded_idx = -1;

    if (s_cache_count > 0) {
        s_bottom_loaded_idx = 0;
        load_creature_item(s_scroll_container, 0);
        lv_obj_update_layout(s_scroll_container);
        update_scroll(s_scroll_container);
    }
}
