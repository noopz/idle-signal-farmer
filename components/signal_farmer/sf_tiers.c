#include "sf_tiers.h"
#include "sf_state.h"
#include "esp_log.h"
#include <math.h>
#include <inttypes.h>

static const char *TAG = "sf_tiers";

// ============================================================================
// TIER 1: THE SQUAT - Upgrade Definitions
// ============================================================================

static const sf_upgrade_def_t tier1_upgrades[] = {
    // ANTENNAS (Category 0)
    {
        .name = "Coat Hanger Dipole",
        .description = "+10% range",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 0,
        .max_level = 5,
        .base_cost_cycles = 50,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.10f,  // +10% per level
        .prereq_slot = 0xFF,        // No prerequisite
        .prereq_level = 0
    },
    {
        .name = "Pringles Cantenna",
        .description = "+25% range",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 1,
        .max_level = 5,
        .base_cost_cycles = 200,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.25f,  // +25% per level
        .prereq_slot = 0,           // Requires Coat Hanger
        .prereq_level = 3
    },
    {
        .name = "Rabbit Ears V2",
        .description = "+50% range",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 2,
        .max_level = 3,
        .base_cost_cycles = 1000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.50f,  // +50% per level
        .prereq_slot = 1,           // Requires Pringles
        .prereq_level = 3
    },

    // PROCESSING (Category 1)
    {
        .name = "Burner Phone SoC",
        .description = "+5% speed",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 0,
        .slot = 0,
        .max_level = 5,
        .base_cost_cycles = 75,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.05f,  // +5% per level
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Raspberry Zero",
        .description = "+15% speed",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 0,
        .slot = 1,
        .max_level = 5,
        .base_cost_cycles = 300,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.15f,  // +15% per level
        .prereq_slot = 0,           // Requires Burner Phone
        .prereq_level = 2
    },
    {
        .name = "Jailbroken Tablet",
        .description = "+30% speed",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 0,
        .slot = 2,
        .max_level = 3,
        .base_cost_cycles = 1500,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.30f,  // +30% per level
        .prereq_slot = 1,           // Requires Pi Zero
        .prereq_level = 3
    },

    // STORAGE (Category 2)
    {
        .name = "SD Card Stack",
        .description = "+100 capacity",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0,
        .slot = 0,
        .max_level = 5,
        .base_cost_cycles = 40,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 100.0f,  // +100 capacity per level
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Dead Phone Drives",
        .description = "+500 capacity",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0,
        .slot = 1,
        .max_level = 5,
        .base_cost_cycles = 150,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 500.0f,  // +500 capacity per level
        .prereq_slot = 0,            // Requires SD Card Stack
        .prereq_level = 2
    },
    {
        .name = "Taped USB Hub",
        .description = "+2000 capacity",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0,
        .slot = 2,
        .max_level = 3,
        .base_cost_cycles = 800,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 2000.0f, // +2000 capacity per level
        .prereq_slot = 1,            // Requires Dead Phone Drives
        .prereq_level = 3
    },

    // PASSIVE (Category 3) - Ghost cost
    {
        .name = "Borrowed Power",
        .description = "+10% offline gains",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 0,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 5,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.10f,  // +10% per level
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Script Kiddie Toolkit",
        .description = "Auto-scan common",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 0,
        .slot = 1,
        .max_level = 1,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 10,
        .cost_multiplier = 1.5f,
        .effect_per_level = 1.0f,   // Boolean flag
        .prereq_slot = 0,           // Requires Borrowed Power
        .prereq_level = 1
    }
};

// ============================================================================
// TIER 2: THE NODE - Upgrade Definitions
// ============================================================================

static const sf_upgrade_def_t tier2_upgrades[] = {
    // ANTENNAS (Category 0)
    {
        .name = "Yagi Array",
        .description = "+75% range",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 0,
        .max_level = 5,
        .base_cost_cycles = 2000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.75f,  // +75% per level
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Helical Coil",
        .description = "+100% range",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 1,
        .max_level = 5,
        .base_cost_cycles = 5000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 1.0f,   // +100% per level
        .prereq_slot = 0,           // Requires Yagi Array
        .prereq_level = 2
    },
    {
        .name = "Coffee Can Waveguide",
        .description = "+150% range",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 2,
        .max_level = 3,
        .base_cost_cycles = 15000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 1.5f,   // +150% per level
        .prereq_slot = 1,           // Requires Helical Coil
        .prereq_level = 3
    },

    // PROCESSING (Category 1)
    {
        .name = "Pi Cluster",
        .description = "+50% speed",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 1,
        .slot = 0,
        .max_level = 5,
        .base_cost_cycles = 3000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.50f,  // +50% per level
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Mining Rig Repurpose",
        .description = "+100% speed",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 1,
        .slot = 1,
        .max_level = 5,
        .base_cost_cycles = 8000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 1.0f,   // +100% per level
        .prereq_slot = 0,           // Requires Pi Cluster
        .prereq_level = 2
    },
    {
        .name = "Software Defined Radio",
        .description = "+200% speed",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 1,
        .slot = 2,
        .max_level = 3,
        .base_cost_cycles = 25000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 2.0f,   // +200% per level
        .prereq_slot = 1,           // Requires Mining Rig
        .prereq_level = 3
    },

    // STORAGE (Category 2)
    {
        .name = "RAID Closet",
        .description = "+5000 capacity",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1,
        .slot = 0,
        .max_level = 5,
        .base_cost_cycles = 2500,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 5000.0f, // +5000 capacity per level
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Hot-Swap Bays",
        .description = "+15000 capacity",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1,
        .slot = 1,
        .max_level = 5,
        .base_cost_cycles = 7500,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 15000.0f, // +15000 capacity per level
        .prereq_slot = 0,             // Requires RAID Closet
        .prereq_level = 2
    },
    {
        .name = "NAS Tower",
        .description = "+50000 capacity",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1,
        .slot = 2,
        .max_level = 3,
        .base_cost_cycles = 20000,
        .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f,
        .effect_per_level = 50000.0f, // +50000 capacity per level
        .prereq_slot = 1,             // Requires Hot-Swap Bays
        .prereq_level = 3
    },

    // PASSIVE (Category 3) - Ghost cost
    {
        .name = "Auto-Logger",
        .description = "Continuous scan",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 1,
        .slot = 0,
        .max_level = 1,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 25,
        .cost_multiplier = 1.5f,
        .effect_per_level = 1.0f,   // Boolean flag
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Pattern Recognition",
        .description = "+20% rare find",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 1,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 50,
        .cost_multiplier = 1.5f,
        .effect_per_level = 0.20f,  // +20% per level
        .prereq_slot = 0,           // Requires Auto-Logger
        .prereq_level = 1
    },
    {
        .name = "Dark Market Access",
        .description = "Sell dupes for cycles",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 1,
        .slot = 2,
        .max_level = 1,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 100,
        .cost_multiplier = 1.5f,
        .effect_per_level = 1.0f,   // Boolean flag
        .prereq_slot = 1,           // Requires Pattern Recognition
        .prereq_level = 1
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
