/**
 * Catch Overlay Screen
 *
 * Implements the catch overlay system - a modal that appears when new creatures
 * are caught. Shows creature details with animations, buttons for navigation
 * (NEXT/SKIP ALL/DONE), and a visual stack effect showing remaining catches.
 */

#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "catch_queue.h"
#include "fingerprint.h"
#include "creature_storage.h"
#include "audio.h"
#include "lvgl.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <inttypes.h>

static const char *TAG = "screen_catch";

// Simple text rating display
static const char *RATING_STRINGS[] = {
    "0 Star", "1 Star", "2 Star", "3 Star", "4 Star", "5 Star",
};

/* State */
static lv_obj_t *s_catch_overlay = NULL;

/* Forward declarations */
static void catch_next_button_event_cb(lv_event_t *e);
static void catch_skip_all_button_event_cb(lv_event_t *e);
static void catch_done_button_event_cb(lv_event_t *e);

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

    // Get creature index (ID)
    uint32_t creature_id = creature_storage_get_index(fp->hash);

    // Calculate current position in queue
    uint8_t total_count = catch_queue_count();
    uint8_t current_position = 1; // We're showing the first item (head of queue)

    // Find the main card container (last child of overlay - shadows are created first)
    uint32_t child_count = lv_obj_get_child_count(s_catch_overlay);
    if (child_count == 0) {
        ESP_LOGE(TAG, "No children in overlay");
        return;
    }
    lv_obj_t *card = lv_obj_get_child(s_catch_overlay, child_count - 1);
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
        char name_str[64];
        snprintf(name_str, sizeof(name_str), "#%03" PRIu32 " %s", creature_id, record.name);
        lv_label_set_text(name_label, name_str);
    }

    // Type and manufacturer label (child 2 of card)
    lv_obj_t *info_label = lv_obj_get_child(card, 2);
    if (info_label) {
        char info_str[64];
        snprintf(info_str, sizeof(info_str), "%s | %s",
                 record.manufacturer, record.type);
        lv_label_set_text(info_label, info_str);
    }

    // Rarity label (child 3 of card)
    lv_obj_t *rarity_label = lv_obj_get_child(card, 3);
    if (rarity_label) {
        int rating = record.rarity;
        if (rating < 0) rating = 0;
        if (rating > 5) rating = 5;

        char rarity_str[64];
        snprintf(rarity_str, sizeof(rarity_str), "%s %s", RATING_STRINGS[rating], get_rarity_name(record.rarity));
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

void nav_show_catch_overlay(const char *name, uint8_t rarity)
{
    // This is the old simple version, now replaced by the queue-based version
    // Kept for backwards compatibility but will show empty if queue is empty
    ESP_LOGW(TAG, "nav_show_catch_overlay called with legacy parameters - use nav_check_catch_queue instead");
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

    // Create shadow cards if there are 2+ items in queue
    uint8_t queue_count = catch_queue_count();
    if (queue_count > 1) {
        // Shadow card 2 (furthest back) - offset 14px top-left, 30% opacity
        lv_obj_t *shadow2 = lv_obj_create(s_catch_overlay);
        lv_obj_set_size(shadow2, 210, 270);
        lv_obj_align(shadow2, LV_ALIGN_CENTER, -14, -14);
        lv_obj_set_style_bg_color(shadow2, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(shadow2, LV_OPA_30, 0);
        lv_obj_set_style_border_width(shadow2, 3, 0);
        lv_obj_set_style_border_color(shadow2, lv_color_hex(0x1976D2), 0);
        lv_obj_set_style_border_opa(shadow2, LV_OPA_30, 0);
        lv_obj_set_style_radius(shadow2, 12, 0);
        lv_obj_clear_flag(shadow2, LV_OBJ_FLAG_SCROLLABLE);

        // Shadow card 1 (middle) - offset 7px top-left, 50% opacity
        lv_obj_t *shadow1 = lv_obj_create(s_catch_overlay);
        lv_obj_set_size(shadow1, 210, 270);
        lv_obj_align(shadow1, LV_ALIGN_CENTER, -7, -7);
        lv_obj_set_style_bg_color(shadow1, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(shadow1, LV_OPA_50, 0);
        lv_obj_set_style_border_width(shadow1, 3, 0);
        lv_obj_set_style_border_color(shadow1, lv_color_hex(0x1976D2), 0);
        lv_obj_set_style_border_opa(shadow1, LV_OPA_50, 0);
        lv_obj_set_style_radius(shadow1, 12, 0);
        lv_obj_clear_flag(shadow1, LV_OBJ_FLAG_SCROLLABLE);
    }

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

    // Rarity stars with color and name (placeholder, will be updated)
    lv_obj_t *rarity_label = lv_label_create(card);
    lv_label_set_text(rarity_label, RATING_STRINGS[3]);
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
