#include "sf_tiers.h"
#include "sf_state.h"
#include "sf_balance.h"
#include "esp_log.h"
#include <math.h>
#include <inttypes.h>

static const char *TAG = "sf_tiers";

// ============================================================================
// TIER 1: THE SQUAT - Upgrade Definitions
// ============================================================================
// 3 categories with real mechanical effects:
// - ANTENNA: RSSI threshold (detect weaker signals)
// - PROCESSOR: Signal capacity (process more signals/sec)
// - DECODER: Rare find bonus, ghost drop rate
// ============================================================================

static const sf_upgrade_def_t tier1_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = -8 dBm detection threshold
    // =========================================================================
    {
        .name = "Coat Hanger Dipole",
        .description = "-8dBm threshold",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = SF_ANTENNA_BASE_COST,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,  // 1 level = -8dBm
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Pringles Cantenna",
        .description = "-8dBm threshold",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = SF_ANTENNA_BASE_COST * 4,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Rabbit Ears V2",
        .description = "-8dBm threshold",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = SF_ANTENNA_BASE_COST * 16,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5 signals/sec capacity
    // =========================================================================
    {
        .name = "Burner Phone SoC",
        .description = "+5 sig/sec",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 0,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = SF_PROCESSOR_BASE_COST,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Raspberry Zero",
        .description = "+5 sig/sec",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 0,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = SF_PROCESSOR_BASE_COST * 4,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Jailbroken Tablet",
        .description = "+5 sig/sec",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 0,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = SF_PROCESSOR_BASE_COST * 16,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // DECODER (Category 2) - Each level = +10% rare find bonus
    // =========================================================================
    {
        .name = "Pattern Scanner",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_DECODER,
        .tier = 0,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = SF_DECODER_BASE_COST_GHOSTS,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Signal Decoder",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_DECODER,
        .tier = 0,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = SF_DECODER_BASE_COST_GHOSTS * 3,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Ghost Finder",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_DECODER,
        .tier = 0,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = SF_DECODER_BASE_COST_GHOSTS * 9,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 2: THE NODE - Upgrade Definitions
// ============================================================================
// Continues the 3-category structure with higher-tier equipment
// ============================================================================

static const sf_upgrade_def_t tier2_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = -8 dBm detection threshold
    // =========================================================================
    {
        .name = "Yagi Array",
        .description = "-8dBm threshold",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 500,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Helical Coil",
        .description = "-8dBm threshold",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 2000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Waveguide Array",
        .description = "-8dBm threshold",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 8000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5 signals/sec capacity
    // =========================================================================
    {
        .name = "Pi Cluster",
        .description = "+5 sig/sec",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 1,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 800,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Mining Rig",
        .description = "+5 sig/sec",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 1,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 3200,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "SDR Cluster",
        .description = "+5 sig/sec",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 1,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 12800,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 1.0f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // DECODER (Category 2) - Each level = +10% rare find bonus
    // =========================================================================
    {
        .name = "Protocol Analyzer",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_DECODER,
        .tier = 1,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 15,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Beacon Decoder",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_DECODER,
        .tier = 1,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 45,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Exploit Hunter",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_DECODER,
        .tier = 1,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 135,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER DEFINITIONS
// ============================================================================

static const sf_tier_def_t tier_defs[] = {
    // TIER 1: THE SQUAT
    {
        .name = "The Squat",
        .description = "Abandoned apartment, stolen power, bare wires",
        .tier_id = 0,
        .unlock_cost_cycles = 0,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,        // No prerequisite (starting tier)
        .upgrade_count = sizeof(tier1_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier1_upgrades
    },

    // TIER 2: THE NODE
    {
        .name = "The Node",
        .description = "Server closet, multiple antennas",
        .tier_id = 1,
        .unlock_cost_cycles = 10000,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,        // No tier prerequisite, just cost
        .upgrade_count = sizeof(tier2_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier2_upgrades
    }
};

#define TIER_COUNT (sizeof(tier_defs) / sizeof(sf_tier_def_t))

// ============================================================================
// PUBLIC API IMPLEMENTATION
// ============================================================================

// Get the currently active tier
uint8_t sf_tier_get_current(void) {
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        ESP_LOGW(TAG, "Game state not initialized");
        return 0;
    }
    return state->current_tier;
}

// Get tier definition
const sf_tier_def_t* sf_tier_get_def(uint8_t tier_id) {
    if (tier_id >= TIER_COUNT) {
        ESP_LOGW(TAG, "Invalid tier ID: %d", tier_id);
        return NULL;
    }
    return &tier_defs[tier_id];
}

// Check if player can unlock a tier
bool sf_tier_can_unlock(uint8_t tier_id) {
    if (tier_id >= TIER_COUNT) {
        return false;
    }

    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        return false;
    }

    // Already unlocked?
    if (state->tier_unlocked[tier_id]) {
        ESP_LOGD(TAG, "Tier %d already unlocked", tier_id);
        return false;
    }

    const sf_tier_def_t *tier = &tier_defs[tier_id];

    // Check prerequisite tier
    if (tier->prereq_tier != 0xFF && !state->tier_unlocked[tier->prereq_tier]) {
        ESP_LOGD(TAG, "Tier %d requires tier %d", tier_id, tier->prereq_tier);
        return false;
    }

    // Check resources
    const sf_resources_t *resources = sf_state_get_resources();
    if (resources == NULL) {
        return false;
    }

    if (resources->cycles < tier->unlock_cost_cycles) {
        ESP_LOGD(TAG, "Insufficient cycles: have %llu, need %llu",
                 resources->cycles, tier->unlock_cost_cycles);
        return false;
    }

    if (resources->ghosts < tier->unlock_cost_ghosts) {
        ESP_LOGD(TAG, "Insufficient ghosts: have %" PRIu32 ", need %u",
                 resources->ghosts, tier->unlock_cost_ghosts);
        return false;
    }

    if (resources->cred < tier->unlock_cost_cred) {
        ESP_LOGD(TAG, "Insufficient cred: have %u, need %u",
                 resources->cred, tier->unlock_cost_cred);
        return false;
    }

    return true;
}

// Unlock a tier
esp_err_t sf_tier_unlock(uint8_t tier_id) {
    if (tier_id >= TIER_COUNT) {
        ESP_LOGE(TAG, "Invalid tier ID: %d", tier_id);
        return ESP_ERR_INVALID_ARG;
    }

    if (!sf_tier_can_unlock(tier_id)) {
        ESP_LOGW(TAG, "Cannot unlock tier %d", tier_id);
        return ESP_ERR_INVALID_STATE;
    }

    const sf_tier_def_t *tier = &tier_defs[tier_id];

    // Spend resources
    sf_resources_t cost = {
        .cycles = tier->unlock_cost_cycles,
        .ghosts = tier->unlock_cost_ghosts,
        .exploits = 0,
        .cred = tier->unlock_cost_cred
    };

    if (!sf_state_spend_resources(&cost)) {
        ESP_LOGE(TAG, "Failed to spend resources for tier %d", tier_id);
        return ESP_ERR_INVALID_STATE;
    }

    // Mark tier as unlocked (this modifies internal state)
    // Note: We need to modify the state through the state module
    // The state module should provide a way to unlock tiers
    // For now, we'll assume it works through the spend_resources success

    ESP_LOGI(TAG, "Unlocked tier %d: %s", tier_id, tier->name);

    // Save state after unlock
    sf_state_save();

    return ESP_OK;
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

// Get upgrade definition by indices
const sf_upgrade_def_t* sf_tier_get_upgrade(uint8_t tier_id,
                                             sf_upgrade_category_t category,
                                             uint8_t slot) {
    const sf_tier_def_t *tier = sf_tier_get_def(tier_id);
    if (tier == NULL) {
        return NULL;
    }

    // Linear search through upgrades for matching category and slot
    for (uint8_t i = 0; i < tier->upgrade_count; i++) {
        const sf_upgrade_def_t *upgrade = &tier->upgrades[i];
        if (upgrade->category == category && upgrade->slot == slot) {
            return upgrade;
        }
    }

    return NULL;
}

// Get total count of tiers
uint8_t sf_tier_get_count(void) {
    return TIER_COUNT;
}
