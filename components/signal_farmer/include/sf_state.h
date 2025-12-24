#pragma once
#include "sf_types.h"
#include "esp_err.h"
#include <stdbool.h>

// Initialize game state (load from NVS or create new)
esp_err_t sf_state_init(void);

// Get current state (read-only)
const sf_game_state_t* sf_state_get(void);

// Resource management
void sf_state_add_resources(const sf_resources_t *resources);
bool sf_state_spend_resources(const sf_resources_t *resources);
const sf_resources_t* sf_state_get_resources(void);

// Multiplier calculation
void sf_state_get_multipliers(sf_multipliers_t *out);

// Persistence
esp_err_t sf_state_save(void);
esp_err_t sf_state_load(void);
esp_err_t sf_state_reset(void);

// Auto-save helpers
uint32_t sf_state_get_time_since_save(void);
bool sf_state_should_autosave(uint32_t interval_seconds);

// Upgrade management (called by upgrade system)
esp_err_t sf_state_increment_upgrade(uint8_t tier, sf_upgrade_category_t category, uint8_t slot);

// Tier management (called by tier system)
esp_err_t sf_state_unlock_tier(uint8_t tier_id);
esp_err_t sf_state_set_current_tier(uint8_t tier_id);

// Discovery tracking (called by BLE scan system)
esp_err_t sf_state_add_discovery(const uint8_t hash[8], sf_rarity_t rarity);

// Statistics (called by various systems)
void sf_state_increment_stat(uint32_t *stat_field);

// Dirty flag system (for event-driven UI updates)
void sf_state_set_dirty(void);
bool sf_state_is_dirty(void);
void sf_state_clear_dirty(void);
