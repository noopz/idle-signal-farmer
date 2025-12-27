#pragma once
#include <stdint.h>
#include <stdbool.h>

// Constants
#define SF_MAX_TIERS 8        // Total number of progression tiers (0-7)

// Resource types
typedef struct {
    uint64_t cycles;      // Basic currency
    uint32_t ghosts;      // Rare currency
    uint16_t exploits;    // Special currency
    uint16_t cred;        // Prestige currency (persistent)
} sf_resources_t;

// Device rarity levels
typedef enum {
    RARITY_COMMON = 0,    // 1-5 cycles
    RARITY_UNCOMMON,      // 10-25 cycles + ghost chance
    RARITY_RARE,          // 50-100 cycles + ghosts
    RARITY_EPIC,          // 200+ cycles + ghosts + exploits
    RARITY_LEGENDARY,     // First discovery = artifact
    RARITY_COUNT
} sf_rarity_t;

// Upgrade categories (matches design document)
typedef enum {
    UPGRADE_CAT_ANTENNA = 0,    // Range: RSSI threshold (cycle cost)
    UPGRADE_CAT_PROCESSOR,      // Speed: Signal capacity (cycle cost)
    UPGRADE_CAT_STORAGE,        // Storage: Discovery capacity (cycle cost)
    UPGRADE_CAT_PASSIVE,        // Passive: Offline/rare find (ghost cost)
    UPGRADE_CAT_COUNT
} sf_upgrade_category_t;

// Upgrade definition (ROM - const)
typedef struct {
    const char *name;           // Display name
    const char *description;    // Short description
    sf_upgrade_category_t category;
    uint8_t tier;               // Which tier this belongs to
    uint8_t slot;               // Position within category (0-2)
    uint8_t max_level;          // Maximum upgrade level
    uint32_t base_cost_cycles;  // Base cost in cycles
    uint16_t base_cost_ghosts;  // Base cost in ghosts (0 = none)
    float cost_multiplier;      // Cost increase per level (1.5 = 50% more each level)
    float effect_per_level;     // Bonus per level (0.10 = +10%)
    uint8_t prereq_slot;        // Required upgrade slot (0xFF = none)
    uint8_t prereq_level;       // Required level of prereq
} sf_upgrade_def_t;

// Tier definition (ROM - const)
typedef struct {
    const char *name;           // "The Squat"
    const char *description;    // "Abandoned apartment..."
    uint8_t tier_id;            // 0-(SF_MAX_TIERS-1)
    uint64_t unlock_cost_cycles;
    uint16_t unlock_cost_ghosts;
    uint8_t unlock_cost_cred;
    uint8_t prereq_tier;        // Must complete this tier first (0xFF = none)
    uint8_t upgrade_count;      // Number of upgrades in this tier
    const sf_upgrade_def_t *upgrades; // Pointer to upgrade array
} sf_tier_def_t;

// Reward calculation result
typedef struct {
    uint32_t cycles;
    uint16_t ghosts;
    uint8_t exploits;
    sf_rarity_t rarity;
    bool is_artifact;           // First epic = permanent bonus
    float proximity_mult;       // RSSI multiplier applied
} sf_reward_t;

// Multiplier sources (for display)
typedef struct {
    float range_mult;           // From antenna upgrades
    float speed_mult;           // From processing upgrades
    float rare_find_mult;       // From passive upgrades
    float offline_mult;         // Offline earning rate
    float proximity_mult;       // Current RSSI bonus
    float diversity_mult;       // From unique discoveries
    float cred_mult;            // From prestige upgrades
} sf_multipliers_t;

// Complete game state (saved to NVS)
typedef struct {
    // Resources
    sf_resources_t resources;
    uint64_t lifetime_cycles;   // For prestige calculation

    // Current tier
    uint8_t current_tier;       // 0-(SF_MAX_TIERS-1)
    bool tier_unlocked[SF_MAX_TIERS];      // Which tiers are accessible

    // Upgrade levels (indexed by tier * 12 + category * 3 + slot)
    uint8_t upgrade_levels[SF_MAX_TIERS * UPGRADE_CAT_COUNT * 3]; // 8 tiers * 4 categories * 3 slots = 96

    // Statistics
    uint32_t total_scans;
    uint32_t total_devices_seen;    // Used for diversity multiplier
    uint16_t unique_manufacturers;
    uint16_t unique_service_uuids;
    uint8_t rarities_found;         // Bitmask of rarities discovered

    // Timestamps
    uint32_t last_save_time;
    uint32_t last_active_time;  // For offline calculation

    // Version for save compatibility
    uint8_t save_version;
} sf_game_state_t;
