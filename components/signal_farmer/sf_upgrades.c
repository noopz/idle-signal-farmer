#include "sf_upgrades.h"
#include "sf_tiers.h"
#include "sf_state.h"
#include "esp_log.h"
#include <math.h>
#include <inttypes.h>

static const char *TAG = "sf_upgrades";

// Helper function to get upgrade definition by indices
extern const sf_upgrade_def_t* sf_tier_get_upgrade(uint8_t tier_id,
                                                     sf_upgrade_category_t category,
                                                     uint8_t slot);

// ============================================================================
// COST CALCULATION
// ============================================================================

// Calculate the cost of an upgrade at a specific level
static uint64_t calculate_cycles_cost(const sf_upgrade_def_t *upgrade, uint8_t level) {
    if (upgrade == NULL || level == 0) {
        return upgrade->base_cost_cycles;
    }

    // Cost = base_cost × (multiplier ^ (level - 1))
    // e.g., base=100, mult=1.5, level=2 → 100 × 1.5^1 = 150
    double cost = (double)upgrade->base_cost_cycles * pow(upgrade->cost_multiplier, level - 1);
    return (uint64_t)cost;
}

static uint16_t calculate_ghosts_cost(const sf_upgrade_def_t *upgrade, uint8_t level) {
    if (upgrade == NULL || level == 0 || upgrade->base_cost_ghosts == 0) {
        return upgrade->base_cost_ghosts;
    }

    // Same formula for ghost costs
    double cost = (double)upgrade->base_cost_ghosts * pow(upgrade->cost_multiplier, level - 1);
    return (uint16_t)cost;
}

// ============================================================================
// PUBLIC API IMPLEMENTATION
// ============================================================================

// Get current level of an upgrade
uint8_t sf_upgrade_get_level(uint8_t tier, sf_upgrade_category_t category, uint8_t slot) {
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        ESP_LOGW(TAG, "Game state not initialized");
        return 0;
    }

    // Validate inputs
    if (tier >= SF_MAX_TIERS || category >= UPGRADE_CAT_COUNT || slot >= 3) {
        ESP_LOGW(TAG, "Invalid upgrade indices: tier=%d, cat=%d, slot=%d", tier, category, slot);
        return 0;
    }

    // Calculate index: tier * 12 + category * 3 + slot
    uint8_t index = (tier * 12) + (category * 3) + slot;

    if (index >= (SF_MAX_TIERS * UPGRADE_CAT_COUNT * 3)) {
        ESP_LOGE(TAG, "Upgrade index out of bounds: %d", index);
        return 0;
    }

    return state->upgrade_levels[index];
}

// Get current effect value of an upgrade
float sf_upgrade_get_effect(const sf_upgrade_def_t *upgrade, uint8_t level) {
    if (upgrade == NULL || level == 0) {
        return 0.0f;
    }

    // Total effect = effect_per_level × level
    // e.g., +10% per level, level 3 = 0.30 (30% total bonus)
    return upgrade->effect_per_level * level;
}

// Check if player can afford an upgrade
bool sf_upgrade_can_afford(const sf_upgrade_def_t *upgrade, uint8_t current_level) {
    if (upgrade == NULL) {
        return false;
    }

    // Cannot upgrade past max level
    if (current_level >= upgrade->max_level) {
        ESP_LOGD(TAG, "Upgrade %s already at max level %d", upgrade->name, upgrade->max_level);
        return false;
    }

    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        return false;
    }

    // Check tier unlock
    if (!state->tier_unlocked[upgrade->tier]) {
        ESP_LOGD(TAG, "Tier %d not unlocked for upgrade %s", upgrade->tier, upgrade->name);
        return false;
    }

    // Check prerequisite upgrade level
    if (upgrade->prereq_slot != 0xFF) {
        uint8_t prereq_level = sf_upgrade_get_level(upgrade->tier,
                                                     upgrade->category,
                                                     upgrade->prereq_slot);
        if (prereq_level < upgrade->prereq_level) {
            ESP_LOGD(TAG, "Upgrade %s requires prereq slot %d at level %d (current: %d)",
                     upgrade->name, upgrade->prereq_slot, upgrade->prereq_level, prereq_level);
            return false;
        }
    }

    // Calculate cost for next level
    uint8_t next_level = current_level + 1;
    uint64_t cycles_cost = calculate_cycles_cost(upgrade, next_level);
    uint16_t ghosts_cost = calculate_ghosts_cost(upgrade, next_level);

    // Check resources
    const sf_resources_t *resources = sf_state_get_resources();
    if (resources == NULL) {
        return false;
    }

    if (resources->cycles < cycles_cost) {
        ESP_LOGD(TAG, "Insufficient cycles for %s: have %llu, need %llu",
                 upgrade->name, resources->cycles, cycles_cost);
        return false;
    }

    if (resources->ghosts < ghosts_cost) {
        ESP_LOGD(TAG, "Insufficient ghosts for %s: have %" PRIu32 ", need %u",
                 upgrade->name, resources->ghosts, ghosts_cost);
        return false;
    }

    return true;
}

// Purchase an upgrade
esp_err_t sf_upgrade_purchase(const sf_upgrade_def_t *upgrade) {
    if (upgrade == NULL) {
        ESP_LOGE(TAG, "Cannot purchase NULL upgrade");
        return ESP_ERR_INVALID_ARG;
    }

    // Get current level
    uint8_t current_level = sf_upgrade_get_level(upgrade->tier,
                                                  upgrade->category,
                                                  upgrade->slot);

    // Check if can afford
    if (!sf_upgrade_can_afford(upgrade, current_level)) {
        ESP_LOGW(TAG, "Cannot afford upgrade %s", upgrade->name);
        return ESP_ERR_INVALID_STATE;
    }

    // Calculate cost
    uint8_t next_level = current_level + 1;
    uint64_t cycles_cost = calculate_cycles_cost(upgrade, next_level);
    uint16_t ghosts_cost = calculate_ghosts_cost(upgrade, next_level);

    // Spend resources
    sf_resources_t cost = {
        .cycles = cycles_cost,
        .ghosts = ghosts_cost,
        .exploits = 0,
        .cred = 0
    };

    if (!sf_state_spend_resources(&cost)) {
        ESP_LOGE(TAG, "Failed to spend resources for upgrade %s", upgrade->name);
        return ESP_ERR_INVALID_STATE;
    }

    // Increment upgrade level through state API
    esp_err_t err = sf_state_increment_upgrade(upgrade->tier, upgrade->category, upgrade->slot);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to increment upgrade level for %s", upgrade->name);
        // Note: Resources were already spent, this is a critical error
        // In production, should handle rollback
        return err;
    }

    ESP_LOGI(TAG, "Purchased upgrade %s: level %d -> %d (cost: %llu cycles, %u ghosts)",
             upgrade->name, current_level, next_level, cycles_cost, ghosts_cost);

    // Mark UI as dirty (resources changed)
    sf_state_set_dirty();

    // Save state after purchase
    sf_state_save();

    return ESP_OK;
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

// Get next upgrade cost (for UI display)
void sf_upgrade_get_next_cost(const sf_upgrade_def_t *upgrade,
                               uint8_t current_level,
                               uint64_t *out_cycles,
                               uint16_t *out_ghosts) {
    if (upgrade == NULL) {
        if (out_cycles) *out_cycles = 0;
        if (out_ghosts) *out_ghosts = 0;
        return;
    }

    uint8_t next_level = current_level + 1;

    if (next_level > upgrade->max_level) {
        if (out_cycles) *out_cycles = 0;
        if (out_ghosts) *out_ghosts = 0;
        return;
    }

    if (out_cycles) {
        *out_cycles = calculate_cycles_cost(upgrade, next_level);
    }

    if (out_ghosts) {
        *out_ghosts = calculate_ghosts_cost(upgrade, next_level);
    }
}

// Check if upgrade is unlocked (tier + prerequisites met)
bool sf_upgrade_is_unlocked(const sf_upgrade_def_t *upgrade) {
    if (upgrade == NULL) {
        return false;
    }

    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        return false;
    }

    // Check tier unlock
    if (!state->tier_unlocked[upgrade->tier]) {
        return false;
    }

    // Check prerequisite upgrade level
    if (upgrade->prereq_slot != 0xFF) {
        uint8_t prereq_level = sf_upgrade_get_level(upgrade->tier,
                                                     upgrade->category,
                                                     upgrade->prereq_slot);
        if (prereq_level < upgrade->prereq_level) {
            return false;
        }
    }

    return true;
}

// Get all upgrades for a specific tier and category
uint8_t sf_upgrade_get_category_upgrades(uint8_t tier_id,
                                          sf_upgrade_category_t category,
                                          const sf_upgrade_def_t **out_upgrades,
                                          uint8_t max_count) {
    if (out_upgrades == NULL || max_count == 0) {
        return 0;
    }

    const sf_tier_def_t *tier = sf_tier_get_def(tier_id);
    if (tier == NULL) {
        return 0;
    }

    uint8_t count = 0;
    for (uint8_t i = 0; i < tier->upgrade_count && count < max_count; i++) {
        const sf_upgrade_def_t *upgrade = &tier->upgrades[i];
        if (upgrade->category == category) {
            out_upgrades[count++] = upgrade;
        }
    }

    return count;
}
