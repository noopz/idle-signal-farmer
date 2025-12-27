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
#include "sf_types.h"

/* Forward declarations for screen creators */
lv_obj_t *create_splash_screen(void *data);
lv_obj_t *create_sf_main_screen(void *data);
lv_obj_t *create_sf_upgrades_screen(void *data);
lv_obj_t *create_sf_tiers_screen(void *data);
lv_obj_t *create_sf_stats_screen(void *data);

/* Shared utility function declarations */
uint32_t get_rarity_color_hex(uint8_t rarity);
const char *get_rarity_name(uint8_t rarity);
void anim_opa_cb(void *obj, int32_t opa);

#endif // SCREEN_COMMON_H
