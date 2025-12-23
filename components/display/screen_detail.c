/**
 * Detail screen implementation for BLE Pokemon
 * Shows detailed information about a selected creature including avatar,
 * device type, rarity, fingerprint, stats, and sighting history
 */

#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "creature_storage.h"
#include "fingerprint.h"
#include "lvgl.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <inttypes.h>

static const char *TAG = "detail_screen";

// Simple text rating display
static const char *RATING_STRINGS[] = {
    "0 Star", "1 Star", "2 Star", "3 Star", "4 Star", "5 Star",
};

/**
 * Create a procedural device avatar icon from hash
 */
static lv_obj_t *create_device_avatar(lv_obj_t *parent, const uint8_t hash[8], const char *type)
{
    // Create avatar container (48x48 pixel box)
    lv_obj_t *avatar = lv_obj_create(parent);
    lv_obj_set_size(avatar, 48, 48);
    lv_obj_clear_flag(avatar, LV_OBJ_FLAG_SCROLLABLE);

    // Derive background color from hash[0-1] (hue component)
    // Use hash bytes to create a deterministic color
    uint16_t hue = ((uint16_t)hash[0] << 8) | hash[1];
    hue = (hue * 360) / 65536; // Convert to 0-360 degree hue

    // Create color with moderate saturation and brightness for good visibility
    lv_color_hsv_t hsv = {
        .h = hue,
        .s = 70,  // 70% saturation
        .v = 60   // 60% brightness
    };
    lv_color_t bg_color = lv_color_hsv_to_rgb(hsv.h, hsv.s, hsv.v);

    // Determine shape based on hash[2]
    uint8_t shape_selector = hash[2] % 3;
    switch (shape_selector) {
        case 0: // Circle
            lv_obj_set_style_radius(avatar, 24, 0); // Half of size for full circle
            break;
        case 1: // Rounded rectangle
            lv_obj_set_style_radius(avatar, 8, 0);
            break;
        case 2: // Diamond-ish (heavily rounded square)
            lv_obj_set_style_radius(avatar, 16, 0);
            break;
    }

    lv_obj_set_style_bg_color(avatar, bg_color, 0);
    lv_obj_set_style_border_width(avatar, 2, 0);
    lv_obj_set_style_border_color(avatar, lv_color_white(), 0);
    lv_obj_set_style_border_opa(avatar, LV_OPA_50, 0);
    lv_obj_set_style_pad_all(avatar, 0, 0);

    // Create symbol in center based on device type and hash[3-4]
    const char *symbol = LV_SYMBOL_BLUETOOTH; // Default

    // First, try to match by device type
    if (type) {
        if (strstr(type, "Phone") || strstr(type, "phone")) {
            symbol = LV_SYMBOL_CALL;
        } else if (strstr(type, "Watch") || strstr(type, "watch") || strstr(type, "Wearable")) {
            symbol = LV_SYMBOL_LOOP;
        } else if (strstr(type, "Headset") || strstr(type, "headset") || strstr(type, "Audio") || strstr(type, "Earbuds")) {
            symbol = LV_SYMBOL_VOLUME_MAX;
        } else if (strstr(type, "Computer") || strstr(type, "computer") || strstr(type, "PC") || strstr(type, "Laptop")) {
            symbol = LV_SYMBOL_SETTINGS;
        } else if (strstr(type, "Display") || strstr(type, "display") || strstr(type, "TV")) {
            symbol = LV_SYMBOL_IMAGE;
        } else if (strstr(type, "Keyboard") || strstr(type, "keyboard") || strstr(type, "Mouse") || strstr(type, "mouse")) {
            symbol = LV_SYMBOL_KEYBOARD;
        } else if (strstr(type, "Sensor") || strstr(type, "sensor")) {
            symbol = LV_SYMBOL_WARNING;
        } else {
            // If type doesn't match known patterns, use hash to select symbol
            uint8_t symbol_selector = hash[3] % 8;
            switch (symbol_selector) {
                case 0: symbol = LV_SYMBOL_BLUETOOTH; break;
                case 1: symbol = LV_SYMBOL_GPS; break;
                case 2: symbol = LV_SYMBOL_WIFI; break;
                case 3: symbol = LV_SYMBOL_BATTERY_FULL; break;
                case 4: symbol = LV_SYMBOL_USB; break;
                case 5: symbol = LV_SYMBOL_SD_CARD; break;
                case 6: symbol = LV_SYMBOL_BELL; break;
                case 7: symbol = LV_SYMBOL_HOME; break;
            }
        }
    }

    // Create centered label with symbol
    lv_obj_t *symbol_label = lv_label_create(avatar);
    lv_label_set_text(symbol_label, symbol);
    lv_obj_set_style_text_color(symbol_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(symbol_label, &lv_font_montserrat_14, 0);
    lv_obj_center(symbol_label);

    // Add a subtle secondary pattern based on hash[4]
    // Small dot in corner for extra uniqueness
    uint8_t dot_position = hash[4] % 4;
    lv_obj_t *dot = lv_obj_create(avatar);
    lv_obj_set_size(dot, 8, 8);
    lv_obj_set_style_radius(dot, 4, 0);
    lv_obj_set_style_bg_color(dot, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_70, 0);
    lv_obj_set_style_border_width(dot, 0, 0);

    switch (dot_position) {
        case 0: lv_obj_align(dot, LV_ALIGN_TOP_LEFT, 4, 4); break;
        case 1: lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -4, 4); break;
        case 2: lv_obj_align(dot, LV_ALIGN_BOTTOM_LEFT, 4, -4); break;
        case 3: lv_obj_align(dot, LV_ALIGN_BOTTOM_RIGHT, -4, -4); break;
    }

    return avatar;
}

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
 * Create detail screen
 */
lv_obj_t *create_detail_screen(void *data)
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

    // === Device avatar icon ===
    lv_obj_t *avatar = create_device_avatar(content, creature.hash, creature.type);
    lv_obj_align(avatar, LV_ALIGN_TOP_LEFT, 0, 0);

    // === Device name (large) - positioned to the right of avatar ===
    lv_obj_t *name_label = lv_label_create(content);
    lv_label_set_text(name_label, creature.name);
    lv_obj_set_style_text_color(name_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(name_label, &lv_font_montserrat_14, 0);
    lv_obj_set_width(name_label, LCD_WIDTH - 30 - 48 - 10); // Subtract avatar width and spacing
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(name_label, LV_ALIGN_TOP_LEFT, 58, 0); // 48px avatar + 10px spacing

    // === Rarity display with color and name ===
    int rating = creature.rarity;
    if (rating < 0) rating = 0;
    if (rating > 5) rating = 5;

    char rarity_str[64];
    snprintf(rarity_str, sizeof(rarity_str), "%s %s", RATING_STRINGS[rating], get_rarity_name(creature.rarity));

    lv_obj_t *rarity_label = lv_label_create(content);
    lv_label_set_text(rarity_label, rarity_str);
    lv_obj_set_style_text_color(rarity_label, lv_color_hex(get_rarity_color_hex(creature.rarity)), 0);
    lv_obj_set_style_text_font(rarity_label, &lv_font_montserrat_14, 0);
    lv_obj_align(rarity_label, LV_ALIGN_TOP_LEFT, 0, 56); // Moved down to make room for avatar

    // === Type and manufacturer info ===
    char type_str[64];
    snprintf(type_str, sizeof(type_str), "Type: %s", creature.type);
    lv_obj_t *type_label = lv_label_create(content);
    lv_label_set_text(type_label, type_str);
    lv_obj_set_style_text_color(type_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_font(type_label, &lv_font_montserrat_14, 0);
    lv_obj_align(type_label, LV_ALIGN_TOP_LEFT, 0, 80);

    char mfr_str[64];
    snprintf(mfr_str, sizeof(mfr_str), "Maker: %s", creature.manufacturer);
    lv_obj_t *mfr_label = lv_label_create(content);
    lv_label_set_text(mfr_label, mfr_str);
    lv_obj_set_style_text_color(mfr_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_font(mfr_label, &lv_font_montserrat_14, 0);
    lv_obj_align(mfr_label, LV_ALIGN_TOP_LEFT, 0, 96);

    char id_str[64];
    snprintf(id_str, sizeof(id_str), "ID: 0x%04X", creature.manufacturer_id);
    lv_obj_t *id_label = lv_label_create(content);
    lv_label_set_text(id_label, id_str);
    lv_obj_set_style_text_color(id_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_font(id_label, &lv_font_montserrat_14, 0);
    lv_obj_align(id_label, LV_ALIGN_TOP_LEFT, 0, 112);

    // === FINGERPRINT Section ===
    lv_obj_t *fp_section = lv_obj_create(content);
    lv_obj_set_size(fp_section, LCD_WIDTH - 30, 65);
    lv_obj_align(fp_section, LV_ALIGN_TOP_LEFT, 0, 138); // Adjusted for avatar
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
    lv_obj_align(stats_section, LV_ALIGN_TOP_LEFT, 0, 213); // Adjusted for avatar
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
    lv_obj_align(services_section, LV_ALIGN_TOP_LEFT, 0, 323); // Adjusted for avatar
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
