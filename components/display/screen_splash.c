/**
 * Splash Screen Implementation
 *
 * Displays the initial splash screen with Signal Farmer branding,
 * version information, and scanning animation.
 */

#include "screen_common.h"
#include "hardware_config.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "screen_splash";

lv_obj_t *create_splash_screen(void *data)
{
    ESP_LOGI(TAG, "Creating splash screen");

    // Create screen with black background
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);

    // =========================================================================
    // Main title - "SIGNAL FARMER"
    // =========================================================================
    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "SIGNAL FARMER");
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff41), 0);  // Matrix green
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -60);

    // =========================================================================
    // Subtitle - "Idle Signal Intelligence"
    // =========================================================================
    lv_obj_t *subtitle = lv_label_create(screen);
    lv_label_set_text(subtitle, "Idle Signal Intelligence");
    lv_obj_set_style_text_color(subtitle, lv_color_hex(0x00d4ff), 0);  // Cyan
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

    // Note: The 2-second delay and transition to Signal Farmer main screen
    // is handled in main.c via vTaskDelay() followed by display_show_sf_main()

    return screen;
}
