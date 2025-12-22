/**
 * Screen Common Internal Header
 *
 * Shared declarations for screen implementation files.
 * This is an internal header used during the refactoring of screens.c
 * into multiple smaller files.
 */

#ifndef SCREEN_COMMON_H
#define SCREEN_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include "lvgl.h"
#include "creature_storage.h"

/* Forward declarations for screen creators */
lv_obj_t *create_splash_screen(void *data);
lv_obj_t *create_list_screen(void *data);
lv_obj_t *create_detail_screen(void *data);
lv_obj_t *create_stats_screen(void *data);

/* Shared utility function declarations */
uint32_t get_rarity_color_hex(uint8_t rarity);
const char *get_rarity_name(uint8_t rarity);
void anim_opa_cb(void *obj, int32_t opa);

/* Navigation function declaration */
void nav_refresh_list(void);

/* Extern declarations for shared state */
extern uint8_t s_selected_creature_hash[8];
extern lv_obj_t *s_list_content;
extern creature_sort_t s_current_sort_mode;

#endif // SCREEN_COMMON_H
