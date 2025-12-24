#pragma once
#include "sf_types.h"
#include "esp_err.h"
#include <stdbool.h>

// Check if player can afford an upgrade
bool sf_upgrade_can_afford(const sf_upgrade_def_t *upgrade, uint8_t current_level);

// Purchase an upgrade
esp_err_t sf_upgrade_purchase(const sf_upgrade_def_t *upgrade);

// Get current level of an upgrade
uint8_t sf_upgrade_get_level(uint8_t tier, sf_upgrade_category_t category, uint8_t slot);

// Get current effect value of an upgrade
float sf_upgrade_get_effect(const sf_upgrade_def_t *upgrade, uint8_t level);

// Get next upgrade cost (for UI display)
void sf_upgrade_get_next_cost(const sf_upgrade_def_t *upgrade,
                               uint8_t current_level,
                               uint64_t *out_cycles,
                               uint16_t *out_ghosts);

// Check if upgrade is unlocked (tier + prerequisites met)
bool sf_upgrade_is_unlocked(const sf_upgrade_def_t *upgrade);

// Get all upgrades for a specific tier and category
uint8_t sf_upgrade_get_category_upgrades(uint8_t tier_id,
                                          sf_upgrade_category_t category,
                                          const sf_upgrade_def_t **out_upgrades,
                                          uint8_t max_count);
