/**
 * Screen Navigation Implementation
 *
 * Manages screen transitions, navigation stack, and overlay system.
 */

#include "screens.h"
#include "hardware_config.h"
#include "creature_storage.h"
#include "catch_queue.h"
#include "audio.h"
#include "fingerprint.h"

#include <string.h>
#include <stdio.h>
#include <inttypes.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "lvgl.h"

static const char *TAG = "screens";

/* Navigation stack */
#define NAV_STACK_MAX_DEPTH 8

typedef struct {
    screen_type_t screen;
    void *data;  // Optional data for the screen
} nav_stack_entry_t;

static nav_stack_entry_t s_nav_stack[NAV_STACK_MAX_DEPTH];
static uint8_t s_nav_stack_depth = 0;
static screen_type_t s_current_screen = SCREEN_SPLASH;

/* Overlay management */
static lv_obj_t *s_catch_overlay = NULL;

/* Selected creature for detail view */
static uint8_t s_selected_creature_hash[8] = {0};

/* List screen refresh object */
static lv_obj_t *s_list_content = NULL;

/* Forward declarations of screen creation functions */
static lv_obj_t *create_splash_screen(void *data);
static lv_obj_t *create_list_screen(void *data);
static lv_obj_t *create_detail_screen(void *data);
static lv_obj_t *create_stats_screen(void *data);

/* Helper functions */
static void populate_list_content(lv_obj_t *container);
static lv_obj_t *create_creature_entry(lv_obj_t *parent, const creature_record_t *creature, uint32_t index);
static uint32_t get_rarity_color_hex(uint8_t rarity);
static const char *get_rarity_name(uint8_t rarity);
static void update_catch_overlay_content(void);

/* Event handlers */
static void back_button_event_cb(lv_event_t *e);
static void stats_button_event_cb(lv_event_t *e);
static void sort_button_event_cb(lv_event_t *e);
static void list_item_event_cb(lv_event_t *e);
static void list_item_delete_cb(lv_event_t *e);
static void catch_next_button_event_cb(lv_event_t *e);
static void catch_skip_all_button_event_cb(lv_event_t *e);
static void catch_done_button_event_cb(lv_event_t *e);

/* Animation helper - wrapper for lv_obj_set_style_opa to match lv_anim_exec_xcb_t signature */
static void anim_opa_cb(void *obj, int32_t opa)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)opa, 0);
}

/**
 * Get screen creation function for given screen type
 */
static lv_obj_t *(*get_screen_creator(screen_type_t screen))(void *)
{
    switch (screen) {
        case SCREEN_SPLASH:
            return create_splash_screen;
        case SCREEN_LIST:
            return create_list_screen;
        case SCREEN_DETAIL:
            return create_detail_screen;
        case SCREEN_STATS:
            return create_stats_screen;
        default:
            ESP_LOGE(TAG, "Unknown screen type: %d", screen);
            return NULL;
    }
}

/**
 * Get screen name for logging
 */
static const char *get_screen_name(screen_type_t screen)
{
    switch (screen) {
        case SCREEN_SPLASH: return "SPLASH";
        case SCREEN_LIST: return "LIST";
        case SCREEN_DETAIL: return "DETAIL";
        case SCREEN_STATS: return "STATS";
        default: return "UNKNOWN";
    }
}

esp_err_t nav_init(void)
{
    ESP_LOGI(TAG, "Initializing navigation system");

    s_nav_stack_depth = 0;
    s_current_screen = SCREEN_SPLASH;
    s_catch_overlay = NULL;

    // Start with splash screen
    nav_goto(SCREEN_SPLASH, NULL);

    return ESP_OK;
}

void nav_goto(screen_type_t screen, void *data)
{
    ESP_LOGI(TAG, "Navigating to %s screen", get_screen_name(screen));

    // Get screen creation function
    lv_obj_t *(*creator)(void *) = get_screen_creator(screen);
    if (!creator) {
        ESP_LOGE(TAG, "No creator function for screen type %d", screen);
        return;
    }

    // Create the new screen
    lv_obj_t *new_screen = creator(data);
    if (!new_screen) {
        ESP_LOGE(TAG, "Failed to create screen");
        return;
    }

    // Push current screen to stack (if not splash)
    if (s_current_screen != SCREEN_SPLASH && s_nav_stack_depth < NAV_STACK_MAX_DEPTH) {
        s_nav_stack[s_nav_stack_depth].screen = s_current_screen;
        s_nav_stack[s_nav_stack_depth].data = NULL;  // Could store data if needed
        s_nav_stack_depth++;
    }

    // Load new screen with fade animation
    lv_screen_load_anim(new_screen, LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);

    // Update current screen
    s_current_screen = screen;
}

bool nav_back(void)
{
    if (s_nav_stack_depth == 0) {
        ESP_LOGW(TAG, "Already at root screen, cannot go back");
        return false;
    }

    // Pop from stack
    s_nav_stack_depth--;
    nav_stack_entry_t prev = s_nav_stack[s_nav_stack_depth];

    ESP_LOGI(TAG, "Navigating back to %s screen", get_screen_name(prev.screen));

    // Get screen creation function
    lv_obj_t *(*creator)(void *) = get_screen_creator(prev.screen);
    if (!creator) {
        ESP_LOGE(TAG, "No creator function for screen type %d", prev.screen);
        return false;
    }

    // Create the previous screen
    lv_obj_t *prev_screen = creator(prev.data);
    if (!prev_screen) {
        ESP_LOGE(TAG, "Failed to create previous screen");
        return false;
    }

    // Load with fade-out animation
    lv_screen_load_anim(prev_screen, LV_SCR_LOAD_ANIM_FADE_OUT, 300, 0, false);

    // Update current screen
    s_current_screen = prev.screen;

    return true;
}

void nav_show_catch_overlay(const char *name, uint8_t rarity)
{
    // This is the old simple version, now replaced by the queue-based version
    // Kept for backwards compatibility but will show empty if queue is empty
    ESP_LOGW(TAG, "nav_show_catch_overlay called with legacy parameters - use nav_check_catch_queue instead");
}

/**
 * Update the catch overlay with current queue item
 */
static void update_catch_overlay_content(void)
{
    if (!s_catch_overlay) {
        return;
    }

    // Get current item from catch queue
    const device_fingerprint_t *fp = catch_queue_peek();
    if (!fp) {
        // Queue is empty, hide overlay
        nav_hide_catch_overlay();
        return;
    }

    // Get creature record from storage
    creature_record_t record;
    esp_err_t ret = creature_storage_get(fp->hash, &record);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get creature from storage");
        nav_hide_catch_overlay();
        return;
    }

    // Calculate current position in queue
    uint8_t total_count = catch_queue_count();
    uint8_t current_position = 1; // We're showing the first item (head of queue)

    // Find the card container (first child of overlay)
    lv_obj_t *card = lv_obj_get_child(s_catch_overlay, 0);
    if (!card) {
        ESP_LOGE(TAG, "Card not found in overlay");
        return;
    }

    // Update all labels by finding them by index
    // Counter label (child 0 of card)
    lv_obj_t *counter_label = lv_obj_get_child(card, 0);
    if (counter_label) {
        char counter_str[32];
        snprintf(counter_str, sizeof(counter_str), "NEW ENTRY! (%u of %u)", current_position, total_count);
        lv_label_set_text(counter_label, counter_str);
    }

    // Name label (child 1 of card)
    lv_obj_t *name_label = lv_obj_get_child(card, 1);
    if (name_label) {
        lv_label_set_text(name_label, record.name);
    }

    // Type and manufacturer label (child 2 of card)
    lv_obj_t *info_label = lv_obj_get_child(card, 2);
    if (info_label) {
        char info_str[64];
        snprintf(info_str, sizeof(info_str), "%s %s %s",
                 record.manufacturer, "·", record.type);
        lv_label_set_text(info_label, info_str);
    }

    // Rarity label (child 3 of card)
    lv_obj_t *rarity_label = lv_obj_get_child(card, 3);
    if (rarity_label) {
        char rarity_str[32];
        int filled = record.rarity;
        int empty = 5 - filled;
        snprintf(rarity_str, sizeof(rarity_str), "%.*s%.*s %s",
                 filled, "★★★★★", empty, "☆☆☆☆☆", get_rarity_name(record.rarity));
        lv_label_set_text(rarity_label, rarity_str);
        lv_obj_set_style_text_color(rarity_label, lv_color_hex(get_rarity_color_hex(record.rarity)), 0);
    }

    // Update buttons (children 4 and 5, or just 4 if last card)
    // Delete existing buttons first
    lv_obj_t *btn1 = lv_obj_get_child(card, 4);
    lv_obj_t *btn2 = lv_obj_get_child(card, 5);
    if (btn1) lv_obj_delete(btn1);
    if (btn2) lv_obj_delete(btn2);

    if (total_count == 1) {
        // Last card - show DONE button
        lv_obj_t *done_btn = lv_button_create(card);
        lv_obj_set_size(done_btn, 180, 40);
        lv_obj_align(done_btn, LV_ALIGN_BOTTOM_MID, 0, -15);
        lv_obj_set_style_bg_color(done_btn, lv_color_hex(0x4CAF50), 0);
        lv_obj_add_event_cb(done_btn, catch_done_button_event_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_t *done_label = lv_label_create(done_btn);
        lv_label_set_text(done_label, "DONE " LV_SYMBOL_OK);
        lv_obj_set_style_text_font(done_label, &lv_font_montserrat_14, 0);
        lv_obj_center(done_label);
    } else {
        // Not last card - show NEXT and SKIP ALL buttons
        lv_obj_t *next_btn = lv_button_create(card);
        lv_obj_set_size(next_btn, 100, 40);
        lv_obj_align(next_btn, LV_ALIGN_BOTTOM_LEFT, 10, -15);
        lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x2196F3), 0);
        lv_obj_add_event_cb(next_btn, catch_next_button_event_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_t *next_label = lv_label_create(next_btn);
        lv_label_set_text(next_label, "NEXT " LV_SYMBOL_RIGHT);
        lv_obj_set_style_text_font(next_label, &lv_font_montserrat_14, 0);
        lv_obj_center(next_label);

        lv_obj_t *skip_btn = lv_button_create(card);
        lv_obj_set_size(skip_btn, 100, 40);
        lv_obj_align(skip_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -15);
        lv_obj_set_style_bg_color(skip_btn, lv_color_hex(0xFF5722), 0);
        lv_obj_add_event_cb(skip_btn, catch_skip_all_button_event_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_t *skip_label = lv_label_create(skip_btn);
        lv_label_set_text(skip_label, "SKIP ALL");
        lv_obj_set_style_text_font(skip_label, &lv_font_montserrat_14, 0);
        lv_obj_center(skip_label);
    }

    // Play catch sound for this creature's rarity
    audio_play_catch(record.rarity);
}

/**
 * Check catch queue and show overlay if needed
 */
void nav_check_catch_queue(void)
{
    // If overlay is already shown, don't create another
    if (s_catch_overlay) {
        return;
    }

    // Check if there are items in the catch queue
    if (catch_queue_count() == 0) {
        return;
    }

    ESP_LOGI(TAG, "Showing catch stack overlay (%u items in queue)", catch_queue_count());

    // Create semi-transparent overlay covering full screen
    s_catch_overlay = lv_obj_create(lv_screen_active());
    lv_obj_set_size(s_catch_overlay, LCD_WIDTH, LCD_HEIGHT);
    lv_obj_set_pos(s_catch_overlay, 0, 0);
    lv_obj_set_style_bg_color(s_catch_overlay, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_catch_overlay, LV_OPA_80, 0);
    lv_obj_set_style_border_width(s_catch_overlay, 0, 0);
    lv_obj_set_style_radius(s_catch_overlay, 0, 0);
    lv_obj_clear_flag(s_catch_overlay, LV_OBJ_FLAG_SCROLLABLE);

    // Create card container with shadow/border styling
    lv_obj_t *card = lv_obj_create(s_catch_overlay);
    lv_obj_set_size(card, 210, 270);
    lv_obj_center(card);
    lv_obj_set_style_bg_color(card, lv_color_white(), 0);
    lv_obj_set_style_border_width(card, 3, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_radius(card, 12, 0);
    lv_obj_set_style_shadow_width(card, 20, 0);
    lv_obj_set_style_shadow_color(card, lv_color_black(), 0);
    lv_obj_set_style_shadow_opa(card, LV_OPA_50, 0);
    lv_obj_set_style_pad_all(card, 15, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    // "NEW ENTRY! (X of Y)" counter
    lv_obj_t *counter_label = lv_label_create(card);
    lv_label_set_text(counter_label, "NEW ENTRY!");
    lv_obj_set_style_text_color(counter_label, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(counter_label, &lv_font_montserrat_14, 0);
    lv_obj_align(counter_label, LV_ALIGN_TOP_MID, 0, 0);

    // Device name
    lv_obj_t *name_label = lv_label_create(card);
    lv_label_set_text(name_label, "Loading...");
    lv_obj_set_style_text_color(name_label, lv_color_black(), 0);
    lv_obj_set_style_text_font(name_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(name_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(name_label, 180);
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(name_label, LV_ALIGN_TOP_MID, 0, 30);

    // Type and manufacturer
    lv_obj_t *info_label = lv_label_create(card);
    lv_label_set_text(info_label, "");
    lv_obj_set_style_text_color(info_label, lv_color_hex(0x666666), 0);
    lv_obj_set_style_text_font(info_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(info_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(info_label, 180);
    lv_obj_align(info_label, LV_ALIGN_TOP_MID, 0, 80);

    // Rarity stars with color and name
    lv_obj_t *rarity_label = lv_label_create(card);
    lv_label_set_text(rarity_label, "★★★☆☆");
    lv_obj_set_style_text_color(rarity_label, lv_color_hex(0xFFD700), 0);
    lv_obj_set_style_text_font(rarity_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(rarity_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(rarity_label, 180);
    lv_obj_align(rarity_label, LV_ALIGN_CENTER, 0, 20);

    // Buttons will be added by update_catch_overlay_content

    // Fade in animation
    lv_obj_set_style_opa(s_catch_overlay, LV_OPA_0, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_catch_overlay);
    lv_anim_set_values(&a, LV_OPA_0, LV_OPA_COVER);
    lv_anim_set_duration(&a, 300);
    lv_anim_set_exec_cb(&a, anim_opa_cb);
    lv_anim_start(&a);

    // Populate with current queue item
    update_catch_overlay_content();
}

void nav_hide_catch_overlay(void)
{
    if (!s_catch_overlay) {
        return;
    }

    ESP_LOGI(TAG, "Hiding catch overlay");
    lv_obj_delete(s_catch_overlay);
    s_catch_overlay = NULL;
}

screen_type_t nav_get_current_screen(void)
{
    return s_current_screen;
}

void nav_refresh_list(void)
{
    if (s_current_screen != SCREEN_LIST || s_list_content == NULL) {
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
// Screen Creation Functions
// =============================================================================

/**
 * Create splash screen
 */
static lv_obj_t *create_splash_screen(void *data)
{
    ESP_LOGI(TAG, "Creating splash screen");

    // Create screen with black background
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);

    // =========================================================================
    // Main title - "BLE POKEDEX"
    // =========================================================================
    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "BLE POKEDEX");
    lv_obj_set_style_text_color(title, lv_color_hex(0x2196F3), 0);  // Blue color
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -60);

    // =========================================================================
    // Subtitle - "Creature Collector"
    // =========================================================================
    lv_obj_t *subtitle = lv_label_create(screen);
    lv_label_set_text(subtitle, "Creature Collector");
    lv_obj_set_style_text_color(subtitle, lv_color_hex(0x888888), 0);  // Gray
    lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(subtitle, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(subtitle, LV_ALIGN_CENTER, 0, -20);

    // =========================================================================
    // Version label - "v1.0.0"
    // =========================================================================
    lv_obj_t *version = lv_label_create(screen);
    lv_label_set_text(version, "v1.0.0");
    lv_obj_set_style_text_color(version, lv_color_hex(0x666666), 0);  // Darker gray
    lv_obj_set_style_text_font(version, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(version, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(version, LV_ALIGN_CENTER, 0, 5);

    // =========================================================================
    // Scanning animation - Spinner widget
    // =========================================================================
    lv_obj_t *spinner = lv_spinner_create(screen);
    lv_obj_set_size(spinner, 50, 50);
    lv_obj_align(spinner, LV_ALIGN_CENTER, 0, 50);
    lv_obj_set_style_arc_color(spinner, lv_color_hex(0x4CAF50), LV_PART_INDICATOR);  // Green spinner
    lv_obj_set_style_arc_width(spinner, 6, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(spinner, lv_color_hex(0x1A1A1A), LV_PART_MAIN);  // Dark background arc
    lv_obj_set_style_arc_width(spinner, 6, LV_PART_MAIN);
    lv_spinner_set_anim_params(spinner, 1000, 200);  // 1 second rotation, 200ms smooth delay

    // =========================================================================
    // "Scanning..." label below spinner
    // =========================================================================
    lv_obj_t *scanning_label = lv_label_create(screen);
    lv_label_set_text(scanning_label, "Scanning...");
    lv_obj_set_style_text_color(scanning_label, lv_color_hex(0x4CAF50), 0);  // Green to match spinner
    lv_obj_set_style_text_font(scanning_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(scanning_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(scanning_label, LV_ALIGN_CENTER, 0, 90);

    // Note: The 2-second delay and transition to list view is handled in main.c
    // via vTaskDelay(pdMS_TO_TICKS(2000)) followed by display_show_collection()

    return screen;
}

/**
 * Create list screen (main pokedex view)
 */
static lv_obj_t *create_list_screen(void *data)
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

    lv_obj_t *sort_label = lv_label_create(sort_btn);
    lv_label_set_text(sort_label, "SORT");
    lv_obj_set_style_text_font(sort_label, &lv_font_montserrat_14, 0);
    lv_obj_center(sort_label);

    return screen;
}

/**
 * Create detail screen
 */
static lv_obj_t *create_detail_screen(void *data)
{
    ESP_LOGI(TAG, "Creating detail screen");

    // Get creature record from storage using s_selected_creature_hash
    creature_record_t creature;
    esp_err_t ret = creature_storage_get(s_selected_creature_hash, &creature);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get creature from storage");
        // Return a simple error screen
        lv_obj_t *error_screen = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(error_screen, lv_color_black(), 0);
        lv_obj_t *error_label = lv_label_create(error_screen);
        lv_label_set_text(error_label, "Error loading creature");
        lv_obj_set_style_text_color(error_label, lv_color_white(), 0);
        lv_obj_center(error_label);
        return error_screen;
    }

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_pad_all(screen, 0, 0);

    // Header with back button
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, LCD_WIDTH, 45);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 5, 0);

    // Back button
    lv_obj_t *back_btn = lv_button_create(header);
    lv_obj_set_size(back_btn, 50, 35);
    lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 3, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x1565C0), 0);
    lv_obj_add_event_cb(back_btn, back_button_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_14, 0);
    lv_obj_center(back_label);

    // Header title
    lv_obj_t *header_title = lv_label_create(header);
    lv_label_set_text(header_title, "DETAILS");
    lv_obj_set_style_text_color(header_title, lv_color_white(), 0);
    lv_obj_set_style_text_font(header_title, &lv_font_montserrat_14, 0);
    lv_obj_align(header_title, LV_ALIGN_CENTER, 10, 0);

    // Scrollable content area
    lv_obj_t *content = lv_obj_create(screen);
    lv_obj_set_size(content, LCD_WIDTH, LCD_HEIGHT - 45);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, 45);
    lv_obj_set_style_bg_color(content, lv_color_black(), 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_radius(content, 0, 0);
    lv_obj_set_style_pad_all(content, 10, 0);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(content, LV_SCROLLBAR_MODE_AUTO);

    // === Device name (large) ===
    lv_obj_t *name_label = lv_label_create(content);
    lv_label_set_text(name_label, creature.name);
    lv_obj_set_style_text_color(name_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(name_label, &lv_font_montserrat_14, 0);
    lv_obj_set_width(name_label, LCD_WIDTH - 30);
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(name_label, LV_ALIGN_TOP_LEFT, 0, 0);

    // === Rarity stars with color and name ===
    char rarity_str[40];
    int filled = creature.rarity;
    int empty = 5 - filled;
    snprintf(rarity_str, sizeof(rarity_str), "%.*s%.*s %s",
             filled, "★★★★★", empty, "☆☆☆☆☆", get_rarity_name(creature.rarity));

    lv_obj_t *rarity_label = lv_label_create(content);
    lv_label_set_text(rarity_label, rarity_str);
    lv_obj_set_style_text_color(rarity_label, lv_color_hex(get_rarity_color_hex(creature.rarity)), 0);
    lv_obj_set_style_text_font(rarity_label, &lv_font_montserrat_14, 0);
    lv_obj_align(rarity_label, LV_ALIGN_TOP_LEFT, 0, 28);

    // === Type and manufacturer info ===
    char type_str[64];
    snprintf(type_str, sizeof(type_str), "Type: %s", creature.type);
    lv_obj_t *type_label = lv_label_create(content);
    lv_label_set_text(type_label, type_str);
    lv_obj_set_style_text_color(type_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_font(type_label, &lv_font_montserrat_14, 0);
    lv_obj_align(type_label, LV_ALIGN_TOP_LEFT, 0, 52);

    char mfr_str[64];
    snprintf(mfr_str, sizeof(mfr_str), "Maker: %s", creature.manufacturer);
    lv_obj_t *mfr_label = lv_label_create(content);
    lv_label_set_text(mfr_label, mfr_str);
    lv_obj_set_style_text_color(mfr_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_font(mfr_label, &lv_font_montserrat_14, 0);
    lv_obj_align(mfr_label, LV_ALIGN_TOP_LEFT, 0, 68);

    char id_str[64];
    snprintf(id_str, sizeof(id_str), "ID: 0x%04X", creature.manufacturer_id);
    lv_obj_t *id_label = lv_label_create(content);
    lv_label_set_text(id_label, id_str);
    lv_obj_set_style_text_color(id_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_font(id_label, &lv_font_montserrat_14, 0);
    lv_obj_align(id_label, LV_ALIGN_TOP_LEFT, 0, 84);

    // === FINGERPRINT Section ===
    lv_obj_t *fp_section = lv_obj_create(content);
    lv_obj_set_size(fp_section, LCD_WIDTH - 30, 65);
    lv_obj_align(fp_section, LV_ALIGN_TOP_LEFT, 0, 110);
    lv_obj_set_style_bg_color(fp_section, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(fp_section, 1, 0);
    lv_obj_set_style_border_color(fp_section, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(fp_section, 4, 0);
    lv_obj_set_style_pad_all(fp_section, 8, 0);

    lv_obj_t *fp_title = lv_label_create(fp_section);
    lv_label_set_text(fp_title, "FINGERPRINT");
    lv_obj_set_style_text_color(fp_title, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(fp_title, &lv_font_montserrat_14, 0);
    lv_obj_align(fp_title, LV_ALIGN_TOP_LEFT, 0, 0);

    // Display hash as hex
    char hash_str[32];
    snprintf(hash_str, sizeof(hash_str), "%02X %02X %02X %02X %02X %02X %02X %02X",
             creature.hash[0], creature.hash[1], creature.hash[2], creature.hash[3],
             creature.hash[4], creature.hash[5], creature.hash[6], creature.hash[7]);

    lv_obj_t *hash_label = lv_label_create(fp_section);
    lv_label_set_text(hash_label, hash_str);
    lv_obj_set_style_text_color(hash_label, lv_color_hex(0x4CAF50), 0);
    lv_obj_set_style_text_font(hash_label, &lv_font_montserrat_14, 0);
    lv_obj_align(hash_label, LV_ALIGN_TOP_LEFT, 0, 20);

    // === STATS Section ===
    lv_obj_t *stats_section = lv_obj_create(content);
    lv_obj_set_size(stats_section, LCD_WIDTH - 30, 100);
    lv_obj_align(stats_section, LV_ALIGN_TOP_LEFT, 0, 185);
    lv_obj_set_style_bg_color(stats_section, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(stats_section, 1, 0);
    lv_obj_set_style_border_color(stats_section, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(stats_section, 4, 0);
    lv_obj_set_style_pad_all(stats_section, 8, 0);

    lv_obj_t *stats_title = lv_label_create(stats_section);
    lv_label_set_text(stats_title, "STATS");
    lv_obj_set_style_text_color(stats_title, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(stats_title, &lv_font_montserrat_14, 0);
    lv_obj_align(stats_title, LV_ALIGN_TOP_LEFT, 0, 0);

    // Convert timestamps to human-readable format (seconds since boot)
    int64_t first_sec = creature.first_seen / 1000000;
    int64_t last_sec = creature.last_seen / 1000000;
    int first_min = first_sec / 60;
    int first_sec_rem = first_sec % 60;
    int last_min = last_sec / 60;
    int last_sec_rem = last_sec % 60;

    char first_seen_str[64];
    snprintf(first_seen_str, sizeof(first_seen_str), "First seen: %dm %ds ago", first_min, first_sec_rem);
    lv_obj_t *first_seen_label = lv_label_create(stats_section);
    lv_label_set_text(first_seen_label, first_seen_str);
    lv_obj_set_style_text_color(first_seen_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(first_seen_label, &lv_font_montserrat_14, 0);
    lv_obj_align(first_seen_label, LV_ALIGN_TOP_LEFT, 0, 18);

    char last_seen_str[64];
    snprintf(last_seen_str, sizeof(last_seen_str), "Last seen: %dm %ds ago", last_min, last_sec_rem);
    lv_obj_t *last_seen_label = lv_label_create(stats_section);
    lv_label_set_text(last_seen_label, last_seen_str);
    lv_obj_set_style_text_color(last_seen_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(last_seen_label, &lv_font_montserrat_14, 0);
    lv_obj_align(last_seen_label, LV_ALIGN_TOP_LEFT, 0, 34);

    char sightings_str[64];
    snprintf(sightings_str, sizeof(sightings_str), "Sightings: %u", creature.sightings);
    lv_obj_t *sightings_label = lv_label_create(stats_section);
    lv_label_set_text(sightings_label, sightings_str);
    lv_obj_set_style_text_color(sightings_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(sightings_label, &lv_font_montserrat_14, 0);
    lv_obj_align(sightings_label, LV_ALIGN_TOP_LEFT, 0, 50);

    char rssi_str[64];
    const char *distance_hint = "";
    if (creature.rssi_best > -50) {
        distance_hint = " (very close!)";
    } else if (creature.rssi_best > -70) {
        distance_hint = " (nearby)";
    } else if (creature.rssi_best > -85) {
        distance_hint = " (far)";
    } else {
        distance_hint = " (very far)";
    }
    snprintf(rssi_str, sizeof(rssi_str), "Best signal: %d dBm%s", creature.rssi_best, distance_hint);
    lv_obj_t *rssi_label = lv_label_create(stats_section);
    lv_label_set_text(rssi_label, rssi_str);
    lv_obj_set_style_text_color(rssi_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(rssi_label, &lv_font_montserrat_14, 0);
    lv_obj_align(rssi_label, LV_ALIGN_TOP_LEFT, 0, 66);

    // === SERVICES Section ===
    lv_obj_t *services_section = lv_obj_create(content);
    lv_obj_set_size(services_section, LCD_WIDTH - 30, 60);
    lv_obj_align(services_section, LV_ALIGN_TOP_LEFT, 0, 295);
    lv_obj_set_style_bg_color(services_section, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(services_section, 1, 0);
    lv_obj_set_style_border_color(services_section, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(services_section, 4, 0);
    lv_obj_set_style_pad_all(services_section, 8, 0);

    lv_obj_t *services_title = lv_label_create(services_section);
    lv_label_set_text(services_title, "SERVICES");
    lv_obj_set_style_text_color(services_title, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(services_title, &lv_font_montserrat_14, 0);
    lv_obj_align(services_title, LV_ALIGN_TOP_LEFT, 0, 0);

    // Since we're passive scan only, show a message
    lv_obj_t *services_info = lv_label_create(services_section);
    lv_label_set_text(services_info, "Passive scan - no service data");
    lv_obj_set_style_text_color(services_info, lv_color_hex(0x666666), 0);
    lv_obj_set_style_text_font(services_info, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(services_info, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_align(services_info, LV_ALIGN_TOP_LEFT, 0, 20);

    return screen;
}

/**
 * Create stats screen
 */
static lv_obj_t *create_stats_screen(void *data)
{
    ESP_LOGI(TAG, "Creating stats screen");

    // Get collection statistics
    collection_stats_t stats;
    creature_storage_get_stats(&stats);

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_pad_all(screen, 0, 0);

    // =========================================================================
    // Header with back button
    // =========================================================================
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, LCD_WIDTH, 45);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 5, 0);

    // Back button
    lv_obj_t *back_btn = lv_button_create(header);
    lv_obj_set_size(back_btn, 50, 35);
    lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 3, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x1565C0), 0);
    lv_obj_add_event_cb(back_btn, back_button_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_14, 0);
    lv_obj_center(back_label);

    // Header title
    lv_obj_t *header_title = lv_label_create(header);
    lv_label_set_text(header_title, "COLLECTION STATS");
    lv_obj_set_style_text_color(header_title, lv_color_white(), 0);
    lv_obj_set_style_text_font(header_title, &lv_font_montserrat_14, 0);
    lv_obj_align(header_title, LV_ALIGN_CENTER, 10, 0);

    // =========================================================================
    // Scrollable content area
    // =========================================================================
    lv_obj_t *content = lv_obj_create(screen);
    lv_obj_set_size(content, LCD_WIDTH, LCD_HEIGHT - 45);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, 45);
    lv_obj_set_style_bg_color(content, lv_color_black(), 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_radius(content, 0, 0);
    lv_obj_set_style_pad_all(content, 10, 0);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(content, LV_SCROLLBAR_MODE_AUTO);

    int y_offset = 0;

    // =========================================================================
    // Big collection count display
    // =========================================================================
    lv_obj_t *count_box = lv_obj_create(content);
    lv_obj_set_size(count_box, 200, 65);
    lv_obj_align(count_box, LV_ALIGN_TOP_MID, 0, y_offset);
    lv_obj_set_style_bg_color(count_box, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_border_width(count_box, 3, 0);
    lv_obj_set_style_border_color(count_box, lv_color_white(), 0);
    lv_obj_set_style_radius(count_box, 8, 0);

    char count_str[32];
    snprintf(count_str, sizeof(count_str), "%lu COLLECTED", stats.total_creatures);
    lv_obj_t *count_label = lv_label_create(count_box);
    lv_label_set_text(count_label, count_str);
    lv_obj_set_style_text_color(count_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(count_label, &lv_font_montserrat_14, 0);
    lv_obj_center(count_label);

    y_offset += 75;

    // =========================================================================
    // BY RARITY section
    // =========================================================================
    lv_obj_t *rarity_section = lv_obj_create(content);
    lv_obj_set_size(rarity_section, LCD_WIDTH - 20, 145);
    lv_obj_align(rarity_section, LV_ALIGN_TOP_LEFT, 0, y_offset);
    lv_obj_set_style_bg_color(rarity_section, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(rarity_section, 1, 0);
    lv_obj_set_style_border_color(rarity_section, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(rarity_section, 4, 0);
    lv_obj_set_style_pad_all(rarity_section, 8, 0);

    lv_obj_t *rarity_title = lv_label_create(rarity_section);
    lv_label_set_text(rarity_title, "BY RARITY");
    lv_obj_set_style_text_color(rarity_title, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(rarity_title, &lv_font_montserrat_14, 0);
    lv_obj_align(rarity_title, LV_ALIGN_TOP_LEFT, 0, 0);

    // Rarity definitions: Common, Uncommon, Rare, Epic, Legendary
    const char *rarity_names[] = {"★☆☆☆☆ Common", "★★☆☆☆ Uncommon", "★★★☆☆ Rare", "★★★★☆ Epic", "★★★★★ Legendary"};
    uint32_t rarity_colors[] = {0x888888, 0x4CAF50, 0x2196F3, 0x9C27B0, 0xFF9800};

    for (int i = 0; i < 5; i++) {
        int row_y = 20 + (i * 24);

        // Rarity label
        lv_obj_t *rarity_label = lv_label_create(rarity_section);
        lv_label_set_text(rarity_label, rarity_names[i]);
        lv_obj_set_style_text_color(rarity_label, lv_color_hex(rarity_colors[i]), 0);
        lv_obj_set_style_text_font(rarity_label, &lv_font_montserrat_14, 0);
        lv_obj_align(rarity_label, LV_ALIGN_TOP_LEFT, 0, row_y);

        // Progress bar
        lv_obj_t *bar = lv_bar_create(rarity_section);
        lv_obj_set_size(bar, 120, 12);
        lv_obj_align(bar, LV_ALIGN_TOP_LEFT, 95, row_y + 2);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0x333333), 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(bar, lv_color_hex(rarity_colors[i]), LV_PART_INDICATOR);
        lv_bar_set_range(bar, 0, stats.total_creatures > 0 ? stats.total_creatures : 1);
        lv_bar_set_value(bar, stats.rarity_counts[i], LV_ANIM_OFF);

        // Count label
        char count_text[8];
        snprintf(count_text, sizeof(count_text), "%lu", stats.rarity_counts[i]);
        lv_obj_t *count_num_label = lv_label_create(rarity_section);
        lv_label_set_text(count_num_label, count_text);
        lv_obj_set_style_text_color(count_num_label, lv_color_white(), 0);
        lv_obj_set_style_text_font(count_num_label, &lv_font_montserrat_14, 0);
        lv_obj_align(count_num_label, LV_ALIGN_TOP_RIGHT, 0, row_y);
    }

    y_offset += 155;

    // =========================================================================
    // BY MANUFACTURER section
    // =========================================================================

    // Count manufacturers by iterating through creatures
    typedef struct {
        char name[24];
        uint32_t count;
    } manufacturer_stat_t;

    manufacturer_stat_t mfr_stats[100] = {0};
    uint32_t mfr_count = 0;

    // Iterator callback to count manufacturers
    typedef struct {
        manufacturer_stat_t *stats;
        uint32_t *count;
    } mfr_context_t;

    mfr_context_t mfr_ctx = {
        .stats = mfr_stats,
        .count = &mfr_count
    };

    // Define iterator callback inline using a helper function
    bool count_mfr_callback(const creature_record_t *record, void *ctx) {
        mfr_context_t *context = (mfr_context_t *)ctx;
        manufacturer_stat_t *stats = context->stats;
        uint32_t *count = context->count;

        // Find or create manufacturer entry
        bool found = false;
        for (uint32_t i = 0; i < *count; i++) {
            if (strcmp(stats[i].name, record->manufacturer) == 0) {
                stats[i].count++;
                found = true;
                break;
            }
        }

        if (!found && *count < 100) {
            strncpy(stats[*count].name, record->manufacturer, sizeof(stats[*count].name) - 1);
            stats[*count].count = 1;
            (*count)++;
        }

        return true;
    }

    creature_storage_iterate(count_mfr_callback, &mfr_ctx);

    // Sort manufacturers by count (bubble sort for small sets)
    for (uint32_t i = 0; i < mfr_count - 1; i++) {
        for (uint32_t j = 0; j < mfr_count - i - 1; j++) {
            if (mfr_stats[j].count < mfr_stats[j + 1].count) {
                manufacturer_stat_t tmp = mfr_stats[j];
                mfr_stats[j] = mfr_stats[j + 1];
                mfr_stats[j + 1] = tmp;
            }
        }
    }

    // Show top 5 manufacturers
    uint32_t top_mfr_count = mfr_count > 5 ? 5 : mfr_count;
    lv_obj_t *mfr_section = lv_obj_create(content);
    lv_obj_set_size(mfr_section, LCD_WIDTH - 20, 20 + (top_mfr_count * 24) + 8);
    lv_obj_align(mfr_section, LV_ALIGN_TOP_LEFT, 0, y_offset);
    lv_obj_set_style_bg_color(mfr_section, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(mfr_section, 1, 0);
    lv_obj_set_style_border_color(mfr_section, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(mfr_section, 4, 0);
    lv_obj_set_style_pad_all(mfr_section, 8, 0);

    lv_obj_t *mfr_title = lv_label_create(mfr_section);
    lv_label_set_text(mfr_title, "BY MANUFACTURER");
    lv_obj_set_style_text_color(mfr_title, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(mfr_title, &lv_font_montserrat_14, 0);
    lv_obj_align(mfr_title, LV_ALIGN_TOP_LEFT, 0, 0);

    for (uint32_t i = 0; i < top_mfr_count; i++) {
        int row_y = 20 + (i * 24);

        // Manufacturer name
        lv_obj_t *mfr_label = lv_label_create(mfr_section);
        lv_label_set_text(mfr_label, mfr_stats[i].name);
        lv_obj_set_style_text_color(mfr_label, lv_color_hex(0xCCCCCC), 0);
        lv_obj_set_style_text_font(mfr_label, &lv_font_montserrat_14, 0);
        lv_obj_align(mfr_label, LV_ALIGN_TOP_LEFT, 0, row_y);

        // Progress bar
        lv_obj_t *bar = lv_bar_create(mfr_section);
        lv_obj_set_size(bar, 95, 12);
        lv_obj_align(bar, LV_ALIGN_TOP_LEFT, 80, row_y + 2);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0x333333), 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0x4CAF50), LV_PART_INDICATOR);
        lv_bar_set_range(bar, 0, stats.total_creatures > 0 ? stats.total_creatures : 1);
        lv_bar_set_value(bar, mfr_stats[i].count, LV_ANIM_OFF);

        // Count label
        char mfr_count_text[8];
        snprintf(mfr_count_text, sizeof(mfr_count_text), "%lu", mfr_stats[i].count);
        lv_obj_t *mfr_count_label = lv_label_create(mfr_section);
        lv_label_set_text(mfr_count_label, mfr_count_text);
        lv_obj_set_style_text_color(mfr_count_label, lv_color_white(), 0);
        lv_obj_set_style_text_font(mfr_count_label, &lv_font_montserrat_14, 0);
        lv_obj_align(mfr_count_label, LV_ALIGN_TOP_RIGHT, 0, row_y);
    }

    y_offset += 20 + (top_mfr_count * 24) + 18;

    // =========================================================================
    // SESSION section
    // =========================================================================
    lv_obj_t *session_section = lv_obj_create(content);
    lv_obj_set_size(session_section, LCD_WIDTH - 20, 90);
    lv_obj_align(session_section, LV_ALIGN_TOP_LEFT, 0, y_offset);
    lv_obj_set_style_bg_color(session_section, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(session_section, 1, 0);
    lv_obj_set_style_border_color(session_section, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(session_section, 4, 0);
    lv_obj_set_style_pad_all(session_section, 8, 0);

    lv_obj_t *session_title = lv_label_create(session_section);
    lv_label_set_text(session_title, "SESSION");
    lv_obj_set_style_text_color(session_title, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(session_title, &lv_font_montserrat_14, 0);
    lv_obj_align(session_title, LV_ALIGN_TOP_LEFT, 0, 0);

    // Calculate scan time from session_start
    int64_t current_time = esp_timer_get_time();
    int64_t elapsed_us = current_time - stats.session_start;
    int64_t elapsed_sec = elapsed_us / 1000000;
    int hours = elapsed_sec / 3600;
    int minutes = (elapsed_sec % 3600) / 60;
    int seconds = elapsed_sec % 60;

    char scan_time_str[32];
    snprintf(scan_time_str, sizeof(scan_time_str), "Scan time:     %02d:%02d:%02d", hours, minutes, seconds);
    lv_obj_t *scan_time_label = lv_label_create(session_section);
    lv_label_set_text(scan_time_label, scan_time_str);
    lv_obj_set_style_text_color(scan_time_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(scan_time_label, &lv_font_montserrat_14, 0);
    lv_obj_align(scan_time_label, LV_ALIGN_TOP_LEFT, 0, 20);

    // Total advertisements (using total_sightings)
    char ads_str[32];
    snprintf(ads_str, sizeof(ads_str), "Advertisements: %lu", stats.total_sightings);
    lv_obj_t *ads_label = lv_label_create(session_section);
    lv_label_set_text(ads_label, ads_str);
    lv_obj_set_style_text_color(ads_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(ads_label, &lv_font_montserrat_14, 0);
    lv_obj_align(ads_label, LV_ALIGN_TOP_LEFT, 0, 38);

    // New this session (for now, show total creatures as we don't track per-session)
    char new_session_str[32];
    snprintf(new_session_str, sizeof(new_session_str), "New this session: %lu", stats.total_creatures);
    lv_obj_t *new_session_label = lv_label_create(session_section);
    lv_label_set_text(new_session_label, new_session_str);
    lv_obj_set_style_text_color(new_session_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(new_session_label, &lv_font_montserrat_14, 0);
    lv_obj_align(new_session_label, LV_ALIGN_TOP_LEFT, 0, 56);

    return screen;
}

// =============================================================================
// Helper Functions
// =============================================================================

/**
 * Get rarity color as hex value
 */
static uint32_t get_rarity_color_hex(uint8_t rarity)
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
static const char *get_rarity_name(uint8_t rarity)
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

    // Get creatures from storage (sorted by most recent)
    #define MAX_DISPLAY_CREATURES 50
    creature_record_t creatures[MAX_DISPLAY_CREATURES];
    uint32_t retrieved = creature_storage_get_page(creatures, MAX_DISPLAY_CREATURES, 0, SORT_RECENT);

    ESP_LOGI(TAG, "Displaying %" PRIu32 " creatures", retrieved);

    // Create entry for each creature
    for (uint32_t i = 0; i < retrieved; i++) {
        create_creature_entry(container, &creatures[i], i + 1);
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
 * Back button event handler
 */
static void back_button_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        nav_back();
    }
}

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
        // TODO: Implement sort options dialog
        ESP_LOGI(TAG, "Sort button clicked");
        // For now, could cycle through sort modes or show a modal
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

/**
 * Catch overlay NEXT button event handler
 */
static void catch_next_button_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "NEXT button clicked");

        // Pop current item from queue
        catch_queue_pop();

        // Update overlay with next item (or hide if queue is empty)
        update_catch_overlay_content();

        // Refresh the list to show the new creature
        nav_refresh_list();
    }
}

/**
 * Catch overlay SKIP ALL button event handler
 */
static void catch_skip_all_button_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "SKIP ALL button clicked");

        // Clear the entire queue
        catch_queue_clear();

        // Hide the overlay
        nav_hide_catch_overlay();

        // Refresh the list to show all new creatures
        nav_refresh_list();
    }
}

/**
 * Catch overlay DONE button event handler (shown on last card)
 */
static void catch_done_button_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "DONE button clicked");

        // Pop the last item from queue
        catch_queue_pop();

        // Hide the overlay (queue should be empty now)
        nav_hide_catch_overlay();

        // Refresh the list to show the new creature
        nav_refresh_list();
    }
}
