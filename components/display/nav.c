/**
 * Navigation Stack and Screen Management
 *
 * Manages screen transitions, navigation stack, and core navigation state.
 * Extracted from screens.c during refactoring.
 */

#include "screen_common.h"
#include "screens.h"

#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "lvgl.h"

static const char *TAG = "nav";

/* Navigation stack */
#define NAV_STACK_MAX_DEPTH 8

typedef struct {
    screen_type_t screen;
    void *data;  // Optional data for the screen
} nav_stack_entry_t;

static nav_stack_entry_t s_nav_stack[NAV_STACK_MAX_DEPTH];
static uint8_t s_nav_stack_depth = 0;
static screen_type_t s_current_screen = SCREEN_SPLASH;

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

screen_type_t nav_get_current_screen(void)
{
    return s_current_screen;
}
