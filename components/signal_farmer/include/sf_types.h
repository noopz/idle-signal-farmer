#pragma once
#include <stdint.h>
#include <stdbool.h>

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

// Upgrade categories (simplified from 4 to 3 active categories)
typedef enum {
    UPGRADE_CAT_ANTENNA = 0,    // RSSI threshold (range)
    UPGRADE_CAT_PROCESSOR,      // Signal capacity (throughput)
    UPGRADE_CAT_DECODER,        // Rare find bonus, ghost drops
    UPGRADE_CAT_UNUSED,         // Reserved for save compatibility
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
    uint8_t tier_id;            // 0-7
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
    bool is_new_discovery;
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
    float streak_mult;          // From discovery streaks
    float cred_mult;            // From prestige upgrades
} sf_multipliers_t;

// Discovery tracking
// NOTE: Reduced to 64 to fit in NVS partition (24KB has ~4KB usable per blob)
// Each entry is ~75 bytes (hash=8, timestamps=8, strings=56, other=3)
// At 64 entries: 64 * 75 = 4800 bytes, fits in NVS blob limit
#define SF_MAX_DISCOVERIES 64  // Track up to 64 unique device hashes

typedef struct {
    uint8_t hash[8];            // Device fingerprint hash
    uint32_t first_seen;        // Timestamp
    uint16_t sightings;         // Times seen
    sf_rarity_t rarity;         // Rarity when first discovered
    // Display fields
    char name[32];              // Device name (broadcast or generated)
    char manufacturer[24];      // Manufacturer name string
    uint16_t manufacturer_id;   // Manufacturer ID code
    uint8_t device_type;        // Device type enum value
} sf_discovery_t;

// Complete game state (saved to NVS)
typedef struct {
    // Resources
    sf_resources_t resources;
    uint64_t lifetime_cycles;   // For prestige calculation

    // Current tier
    uint8_t current_tier;       // 0-7
    bool tier_unlocked[8];      // Which tiers are accessible

    // Upgrade levels (indexed by tier * 12 + category * 3 + slot)
    uint8_t upgrade_levels[96]; // 8 tiers * 4 categories * 3 slots

    // Discoveries
    uint16_t discovery_count;
    sf_discovery_t discoveries[SF_MAX_DISCOVERIES];

    // Statistics
    uint32_t total_scans;
    uint32_t total_devices_seen;
    uint16_t unique_manufacturers;
    uint16_t unique_service_uuids;
    uint8_t rarities_found;     // Bitmask of rarities discovered

    // Streak tracking
    uint32_t last_discovery_time;
    uint8_t current_streak;

    // Timestamps
    uint32_t last_save_time;
    uint32_t last_active_time;  // For offline calculation

    // Version for save compatibility
    uint8_t save_version;
} sf_game_state_t;
