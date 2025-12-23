/**
 * Statistics Screen Implementation
 *
 * Displays collection statistics including:
 * - Total creatures collected
 * - Breakdown by rarity (Common, Uncommon, Rare, Epic, Legendary)
 * - Breakdown by manufacturer (top 5)
 * - Session statistics (scan time, advertisements, new creatures)
 */

#include "screen_common.h"
#include "screens.h"
#include "hardware_config.h"
#include "creature_storage.h"
#include "lvgl.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

static const char *TAG = "screen_stats";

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

// =============================================================================
// Manufacturer Statistics Types and Callbacks (file-scope for clang compat)
// =============================================================================

typedef struct {
    char name[24];
    uint32_t count;
} manufacturer_stat_t;

typedef struct {
    manufacturer_stat_t *stats;
    uint32_t *count;
} mfr_context_t;

static bool count_mfr_callback(const creature_record_t *record, void *ctx)
{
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

// =============================================================================
// Screen Creation
// =============================================================================

lv_obj_t *create_stats_screen(void *data)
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
    snprintf(count_str, sizeof(count_str), "%" PRIu32 " COLLECTED", stats.total_creatures);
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
    lv_obj_clear_flag(rarity_section, LV_OBJ_FLAG_SCROLLABLE);  // No scrollbars

    lv_obj_t *rarity_title = lv_label_create(rarity_section);
    lv_label_set_text(rarity_title, "BY RARITY");
    lv_obj_set_style_text_color(rarity_title, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_font(rarity_title, &lv_font_montserrat_14, 0);
    lv_obj_align(rarity_title, LV_ALIGN_TOP_LEFT, 0, 0);

    for (int i = 0; i < 5; i++) {
        int row_y = 20 + (i * 24);

        // Get rarity name and color from helper functions
        const char *rarity_name = get_rarity_name(i);
        uint32_t rarity_color = get_rarity_color_hex(i);

        // Rarity label
        lv_obj_t *rarity_label = lv_label_create(rarity_section);
        lv_label_set_text(rarity_label, rarity_name);
        lv_obj_set_style_text_color(rarity_label, lv_color_hex(rarity_color), 0);
        lv_obj_set_style_text_font(rarity_label, &lv_font_montserrat_14, 0);
        lv_obj_align(rarity_label, LV_ALIGN_TOP_LEFT, 0, row_y);

        // Progress bar
        lv_obj_t *bar = lv_bar_create(rarity_section);
        lv_obj_set_size(bar, 120, 12);
        lv_obj_align(bar, LV_ALIGN_TOP_LEFT, 95, row_y + 2);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0x333333), 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(bar, lv_color_hex(rarity_color), LV_PART_INDICATOR);
        lv_bar_set_range(bar, 0, stats.total_creatures > 0 ? stats.total_creatures : 1);
        lv_bar_set_value(bar, stats.rarity_counts[i], LV_ANIM_OFF);

        // Count label
        char count_text[8];
        snprintf(count_text, sizeof(count_text), "%" PRIu32, stats.rarity_counts[i]);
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
    manufacturer_stat_t mfr_stats[100] = {0};
    uint32_t mfr_count = 0;

    mfr_context_t mfr_ctx = {
        .stats = mfr_stats,
        .count = &mfr_count
    };

    creature_storage_iterate(count_mfr_callback, &mfr_ctx);

    // Sort manufacturers by count (bubble sort for small sets)
    // Guard against underflow when mfr_count is 0 or 1
    for (uint32_t i = 0; i + 1 < mfr_count; i++) {
        for (uint32_t j = 0; j + i + 1 < mfr_count; j++) {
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
    lv_obj_clear_flag(mfr_section, LV_OBJ_FLAG_SCROLLABLE);  // No scrollbars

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
        snprintf(mfr_count_text, sizeof(mfr_count_text), "%" PRIu32, mfr_stats[i].count);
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
    lv_obj_clear_flag(session_section, LV_OBJ_FLAG_SCROLLABLE);  // No scrollbars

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
    snprintf(ads_str, sizeof(ads_str), "Advertisements: %" PRIu32, stats.total_sightings);
    lv_obj_t *ads_label = lv_label_create(session_section);
    lv_label_set_text(ads_label, ads_str);
    lv_obj_set_style_text_color(ads_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(ads_label, &lv_font_montserrat_14, 0);
    lv_obj_align(ads_label, LV_ALIGN_TOP_LEFT, 0, 38);

    // New this session
    char new_session_str[32];
    snprintf(new_session_str, sizeof(new_session_str), "New this session: %" PRIu32, stats.session_new_creatures);
    lv_obj_t *new_session_label = lv_label_create(session_section);
    lv_label_set_text(new_session_label, new_session_str);
    lv_obj_set_style_text_color(new_session_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(new_session_label, &lv_font_montserrat_14, 0);
    lv_obj_align(new_session_label, LV_ALIGN_TOP_LEFT, 0, 56);

    return screen;
}
