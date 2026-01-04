# Signal Farmer - Implementation Plan (Tiers 1-2)

## Overview

This document outlines the implementation plan for the Signal Farmer idle game, focusing on Tiers 1-2 while establishing an extensible architecture for future tiers.

---

## Architecture Principles

1. **Data-Driven Design**: Tiers, upgrades, and rewards defined in data structures, not hardcoded logic
2. **Static Allocation**: No malloc/free - all game state uses fixed-size structures
3. **Separation of Concerns**: Game logic, UI, and BLE integration are separate components
4. **Easy Extension**: Adding new tiers = adding new data entries, no code changes

---

## Component Structure

```
components/
├── signal_farmer/           # NEW: Core game logic
│   ├── include/
│   │   ├── sf_types.h       # Type definitions
│   │   ├── sf_state.h       # Game state management
│   │   ├── sf_rewards.h     # BLE → resource calculation
│   │   ├── sf_upgrades.h    # Upgrade system
│   │   └── sf_tiers.h       # Tier definitions
│   ├── sf_state.c
│   ├── sf_rewards.c
│   ├── sf_upgrades.c
│   ├── sf_tiers.c
│   └── CMakeLists.txt
│
├── display/
│   ├── screen_farm_main.c   # NEW: Main game screen
│   ├── screen_farm_upgrades.c # NEW: Upgrade selection
│   └── screen_farm_tiers.c  # NEW: Tier selection
```

---

## Phase 1: Core Data Structures

### 1.1 Type Definitions (`sf_types.h`)

```c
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

// Upgrade categories
typedef enum {
    UPGRADE_CAT_ANTENNA = 0,
    UPGRADE_CAT_PROCESSING,
    UPGRADE_CAT_STORAGE,
    UPGRADE_CAT_PASSIVE,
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
#define SF_MAX_DISCOVERIES 512  // Track up to 512 unique device hashes

typedef struct {
    uint8_t hash[8];            // Device fingerprint hash
    uint32_t first_seen;        // Timestamp
    uint16_t sightings;         // Times seen
    sf_rarity_t rarity;         // Rarity when first discovered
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
```

### 1.2 Tier Data (`sf_tiers.c`)

```c
#include "sf_tiers.h"

// Tier 1: The Squat - Upgrades
static const sf_upgrade_def_t s_tier1_upgrades[] = {
    // Antennas
    {
        .name = "Coat Hanger",
        .description = "Bent wire antenna",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0, .slot = 0, .max_level = 5,
        .base_cost_cycles = 50, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.10f,
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Pringles Can",
        .description = "Classic cantenna",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0, .slot = 1, .max_level = 5,
        .base_cost_cycles = 200, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.15f,
        .prereq_slot = 0, .prereq_level = 3
    },
    {
        .name = "Rabbit Ears",
        .description = "Salvaged TV antenna",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0, .slot = 2, .max_level = 5,
        .base_cost_cycles = 1000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.6f, .effect_per_level = 0.20f,
        .prereq_slot = 1, .prereq_level = 3
    },
    // Processing
    {
        .name = "Burner Phone",
        .description = "Repurposed SoC",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 0, .slot = 0, .max_level = 5,
        .base_cost_cycles = 75, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.05f,
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Pi Zero",
        .description = "Bare minimum",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 0, .slot = 1, .max_level = 5,
        .base_cost_cycles = 300, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.10f,
        .prereq_slot = 0, .prereq_level = 2
    },
    {
        .name = "Jailbreak Tab",
        .description = "Touch interface",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 0, .slot = 2, .max_level = 5,
        .base_cost_cycles = 1500, .base_cost_ghosts = 0,
        .cost_multiplier = 1.6f, .effect_per_level = 0.15f,
        .prereq_slot = 1, .prereq_level = 3
    },
    // Storage
    {
        .name = "SD Stack",
        .description = "Duct-taped cards",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0, .slot = 0, .max_level = 5,
        .base_cost_cycles = 40, .base_cost_ghosts = 0,
        .cost_multiplier = 1.4f, .effect_per_level = 100.0f, // Flat capacity
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Dead Phones",
        .description = "Scavenged flash",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0, .slot = 1, .max_level = 5,
        .base_cost_cycles = 150, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 500.0f,
        .prereq_slot = 0, .prereq_level = 2
    },
    {
        .name = "USB Hub",
        .description = "Taped together",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0, .slot = 2, .max_level = 5,
        .base_cost_cycles = 800, .base_cost_ghosts = 0,
        .cost_multiplier = 1.6f, .effect_per_level = 2000.0f,
        .prereq_slot = 1, .prereq_level = 3
    },
    // Passive (cost ghosts)
    {
        .name = "Borrowed Power",
        .description = "+10% offline",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 0, .slot = 0, .max_level = 3,
        .base_cost_cycles = 0, .base_cost_ghosts = 5,
        .cost_multiplier = 2.0f, .effect_per_level = 0.10f,
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Script Kiddie",
        .description = "Auto-scan",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 0, .slot = 1, .max_level = 1,
        .base_cost_cycles = 0, .base_cost_ghosts = 10,
        .cost_multiplier = 1.0f, .effect_per_level = 1.0f, // Binary unlock
        .prereq_slot = 0, .prereq_level = 1
    },
};

// Tier 2: The Node - Upgrades
static const sf_upgrade_def_t s_tier2_upgrades[] = {
    // Antennas
    {
        .name = "Yagi Array",
        .description = "Directional beam",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1, .slot = 0, .max_level = 5,
        .base_cost_cycles = 2000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.25f,
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Helical Coil",
        .description = "Circular polarize",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1, .slot = 1, .max_level = 5,
        .base_cost_cycles = 5000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.30f,
        .prereq_slot = 0, .prereq_level = 2
    },
    {
        .name = "Coffee Waveguide",
        .description = "DIY microwave",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1, .slot = 2, .max_level = 5,
        .base_cost_cycles = 15000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.6f, .effect_per_level = 0.40f,
        .prereq_slot = 1, .prereq_level = 3
    },
    // Processing
    {
        .name = "Pi Cluster",
        .description = "4x networked",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 1, .slot = 0, .max_level = 5,
        .base_cost_cycles = 3000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.20f,
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Mining Rig",
        .description = "GPU repurpose",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 1, .slot = 1, .max_level = 5,
        .base_cost_cycles = 8000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 0.30f,
        .prereq_slot = 0, .prereq_level = 2
    },
    {
        .name = "SDR Module",
        .description = "Software radio",
        .category = UPGRADE_CAT_PROCESSING,
        .tier = 1, .slot = 2, .max_level = 5,
        .base_cost_cycles = 25000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.6f, .effect_per_level = 0.50f,
        .prereq_slot = 1, .prereq_level = 3
    },
    // Storage
    {
        .name = "RAID Closet",
        .description = "Proper redundancy",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1, .slot = 0, .max_level = 5,
        .base_cost_cycles = 2500, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 5000.0f,
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Hot-Swap",
        .description = "Quick rotation",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1, .slot = 1, .max_level = 5,
        .base_cost_cycles = 7500, .base_cost_ghosts = 0,
        .cost_multiplier = 1.5f, .effect_per_level = 15000.0f,
        .prereq_slot = 0, .prereq_level = 2
    },
    {
        .name = "NAS Tower",
        .description = "Network attached",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1, .slot = 2, .max_level = 5,
        .base_cost_cycles = 20000, .base_cost_ghosts = 0,
        .cost_multiplier = 1.6f, .effect_per_level = 50000.0f,
        .prereq_slot = 1, .prereq_level = 3
    },
    // Passive
    {
        .name = "Auto-Logger",
        .description = "Continuous scan",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 1, .slot = 0, .max_level = 3,
        .base_cost_cycles = 0, .base_cost_ghosts = 25,
        .cost_multiplier = 2.0f, .effect_per_level = 0.15f,
        .prereq_slot = 0xFF, .prereq_level = 0
    },
    {
        .name = "Pattern AI",
        .description = "+20% rare find",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 1, .slot = 1, .max_level = 3,
        .base_cost_cycles = 0, .base_cost_ghosts = 50,
        .cost_multiplier = 2.0f, .effect_per_level = 0.20f,
        .prereq_slot = 0, .prereq_level = 1
    },
    {
        .name = "Dark Market",
        .description = "Sell duplicates",
        .category = UPGRADE_CAT_PASSIVE,
        .tier = 1, .slot = 2, .max_level = 1,
        .base_cost_cycles = 0, .base_cost_ghosts = 100,
        .cost_multiplier = 1.0f, .effect_per_level = 1.0f,
        .prereq_slot = 1, .prereq_level = 2
    },
};

// Tier definitions
static const sf_tier_def_t s_tiers[] = {
    {
        .name = "The Squat",
        .description = "Abandoned apartment",
        .tier_id = 0,
        .unlock_cost_cycles = 0,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,
        .upgrade_count = 11,
        .upgrades = s_tier1_upgrades
    },
    {
        .name = "The Node",
        .description = "Server closet",
        .tier_id = 1,
        .unlock_cost_cycles = 10000,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0,
        .upgrade_count = 12,
        .upgrades = s_tier2_upgrades
    },
    // Tiers 3-8 defined similarly when needed
};

const sf_tier_def_t* sf_get_tier(uint8_t tier_id) {
    if (tier_id >= sizeof(s_tiers) / sizeof(s_tiers[0])) {
        return NULL;
    }
    return &s_tiers[tier_id];
}

uint8_t sf_get_tier_count(void) {
    return sizeof(s_tiers) / sizeof(s_tiers[0]);
}
```

---

## Phase 2: Game State Management

### 2.1 State API (`sf_state.h`)

```c
#pragma once
#include "sf_types.h"

// Initialize game state (load from NVS or create new)
esp_err_t sf_state_init(void);

// Get current state (read-only)
const sf_game_state_t* sf_state_get(void);

// Resource management
void sf_add_cycles(uint64_t amount);
void sf_add_ghosts(uint32_t amount);
void sf_add_exploits(uint16_t amount);
bool sf_spend_cycles(uint64_t amount);
bool sf_spend_ghosts(uint32_t amount);

// Upgrade management
uint8_t sf_get_upgrade_level(uint8_t tier, sf_upgrade_category_t cat, uint8_t slot);
bool sf_can_afford_upgrade(const sf_upgrade_def_t *upgrade);
bool sf_can_unlock_upgrade(const sf_upgrade_def_t *upgrade);
esp_err_t sf_purchase_upgrade(const sf_upgrade_def_t *upgrade);

// Tier management
bool sf_is_tier_unlocked(uint8_t tier);
bool sf_can_unlock_tier(uint8_t tier);
esp_err_t sf_unlock_tier(uint8_t tier);
void sf_set_current_tier(uint8_t tier);

// Discovery tracking
bool sf_is_device_known(const uint8_t hash[8]);
void sf_record_discovery(const uint8_t hash[8], sf_rarity_t rarity);

// Multiplier calculation
void sf_calculate_multipliers(sf_multipliers_t *out);

// Offline progression
uint64_t sf_calculate_offline_earnings(uint32_t seconds_away);
void sf_apply_offline_earnings(void);

// Persistence
esp_err_t sf_state_save(void);
esp_err_t sf_state_load(void);

// Prestige
uint16_t sf_calculate_prestige_reward(void);
esp_err_t sf_perform_prestige(void);
```

---

## Phase 3: Reward Calculation

### 3.1 Reward API (`sf_rewards.h`)

```c
#pragma once
#include "sf_types.h"
#include "fingerprint.h"

// Calculate reward for a scanned device
sf_reward_t sf_calculate_reward(const device_fingerprint_t *fp, int8_t rssi);

// Determine rarity from device features
sf_rarity_t sf_determine_rarity(const fingerprint_features_t *features);

// Apply reward to game state
void sf_apply_reward(const sf_reward_t *reward);

// Get cycles per second rate (for display)
float sf_get_cycles_per_second(void);
```

### 3.2 Reward Implementation (`sf_rewards.c`)

```c
#include "sf_rewards.h"
#include "sf_state.h"

// Base rewards by rarity
static const uint32_t BASE_CYCLES[] = {
    2,      // COMMON
    15,     // UNCOMMON
    60,     // RARE
    200,    // EPIC
    500     // LEGENDARY
};

static const uint16_t BASE_GHOSTS[] = {
    0,      // COMMON
    1,      // UNCOMMON (chance)
    3,      // RARE
    8,      // EPIC
    20      // LEGENDARY
};

// RSSI to multiplier
static float rssi_to_multiplier(int8_t rssi) {
    if (rssi >= -40) return 3.0f;
    if (rssi >= -50) return 2.5f;
    if (rssi >= -60) return 2.0f;
    if (rssi >= -70) return 1.5f;
    if (rssi >= -80) return 1.0f;
    return 0.5f;
}

sf_rarity_t sf_determine_rarity(const fingerprint_features_t *f) {
    // Legendary: Medical devices, unknown protocol + custom UUID
    if (f->appearance == 0x0340 || // Heart rate sensor
        f->appearance == 0x0380 || // Blood pressure
        (f->manufacturer_id == 0x0000 && f->service_uuids_128_count > 0)) {
        return RARITY_LEGENDARY;
    }

    // Epic: Custom service UUIDs, SHIELD, Aranet
    if (f->service_uuids_128_count > 0 ||
        (f->service_uuids_16_count > 0 && f->service_uuids_16[0] == 0x3456)) {
        return RARITY_EPIC;
    }

    // Rare: Named device + uncommon manufacturer, or smart home
    bool has_name = f->device_name[0] != '\0';
    bool common_mfr = (f->manufacturer_id == 0x004C ||
                       f->manufacturer_id == 0x0075 ||
                       f->manufacturer_id == 0x0006);

    if ((has_name && !common_mfr) ||
        f->service_uuids_16_count > 2) {
        return RARITY_RARE;
    }

    // Uncommon: Named device, AirPods, fitness trackers
    if (has_name ||
        f->appearance == 0x00C0 || // Watch
        (f->manufacturer_id == 0x004C && f->manufacturer_data[0] == 0x07)) {
        return RARITY_UNCOMMON;
    }

    return RARITY_COMMON;
}

sf_reward_t sf_calculate_reward(const device_fingerprint_t *fp, int8_t rssi) {
    sf_reward_t reward = {0};

    // Determine rarity
    reward.rarity = sf_determine_rarity(&fp->features);

    // Check if new discovery
    reward.is_new_discovery = !sf_is_device_known(fp->hash);

    // Base rewards
    reward.cycles = BASE_CYCLES[reward.rarity];
    reward.ghosts = BASE_GHOSTS[reward.rarity];

    // Proximity multiplier
    reward.proximity_mult = rssi_to_multiplier(rssi);
    reward.cycles = (uint32_t)(reward.cycles * reward.proximity_mult);

    // New discovery bonus (10x for first time)
    if (reward.is_new_discovery) {
        reward.cycles *= 10;
        reward.ghosts *= 2;

        // Epic first discovery = artifact
        if (reward.rarity >= RARITY_EPIC) {
            reward.is_artifact = true;
        }
    }

    // Get multipliers from upgrades
    sf_multipliers_t mults;
    sf_calculate_multipliers(&mults);

    // Apply multipliers
    float total_mult = mults.range_mult * mults.diversity_mult *
                       mults.streak_mult * mults.cred_mult;

    reward.cycles = (uint32_t)(reward.cycles * total_mult);
    reward.ghosts = (uint16_t)(reward.ghosts * mults.rare_find_mult);

    // Exploits only from epic+
    if (reward.rarity >= RARITY_EPIC && reward.is_new_discovery) {
        reward.exploits = 1;
    }

    return reward;
}
```

---

## Phase 4: BLE Integration

### 4.1 Hook into Fingerprint Callback

Modify `fingerprint.c` to call game reward system:

```c
// In fingerprint_process_scan(), after determining new device:

#include "sf_rewards.h"
#include "sf_state.h"

// After: if (is_new_device) { ... }
if (is_new_device) {
    // Calculate and apply game rewards
    sf_reward_t reward = sf_calculate_reward(&s_last_fingerprint, scan->rssi);
    sf_apply_reward(&reward);

    // Record discovery
    if (reward.is_new_discovery) {
        sf_record_discovery(s_last_fingerprint.hash, reward.rarity);
    }

    // Existing code: add to creature storage, catch queue, etc.
}
```

---

## Phase 5: UI Screens

### 5.1 Main Farm Screen (`screen_farm_main.c`)

```c
// Main game screen showing:
// - Current tier name and icon
// - Resource counts (cycles, ghosts, exploits)
// - Scanning animation
// - Recent catches with rewards
// - Cycles per second rate
// - Bottom navigation

void screen_farm_main_create(void);
void screen_farm_main_update(void);  // Called every frame
void screen_farm_main_destroy(void);
```

### 5.2 Upgrades Screen (`screen_farm_upgrades.c`)

```c
// Upgrade selection showing:
// - Category tabs (Antenna/Process/Storage/Passive)
// - List of upgrades with levels and costs
// - Current bonuses summary
// - Buy button

void screen_farm_upgrades_create(void);
void screen_farm_upgrades_set_category(sf_upgrade_category_t cat);
void screen_farm_upgrades_destroy(void);
```

### 5.3 Tiers Screen (`screen_farm_tiers.c`)

```c
// Tier selection showing:
// - List of all tiers with unlock status
// - Current tier highlighted
// - Progress percentage per tier
// - Unlock button for next tier

void screen_farm_tiers_create(void);
void screen_farm_tiers_destroy(void);
```

---

## Phase 6: Implementation Order

### Week 1: Foundation
- [ ] Create `signal_farmer` component structure
- [ ] Define all types in `sf_types.h`
- [ ] Implement tier/upgrade data for Tiers 1-2
- [ ] Implement `sf_state.c` with NVS persistence
- [ ] Unit test state save/load

### Week 2: Game Logic
- [ ] Implement `sf_rewards.c` reward calculation
- [ ] Implement `sf_upgrades.c` upgrade purchase logic
- [ ] Implement multiplier calculation
- [ ] Hook into fingerprint callback
- [ ] Test with real BLE scanning

### Week 3: Basic UI
- [ ] Create main farm screen with resource display
- [ ] Create scanning animation
- [ ] Create recent catches list
- [ ] Implement screen navigation

### Week 4: Full UI
- [ ] Create upgrades screen with category tabs
- [ ] Create tier selection screen
- [ ] Add upgrade purchase flow
- [ ] Add tier unlock flow
- [ ] Polish animations and transitions

### Week 5: Polish
- [ ] Offline progression calculation
- [ ] Discovery streaks
- [ ] Diversity bonuses
- [ ] Sound effects (if audio fixed)
- [ ] Balance testing and tuning

---

## File Checklist

```
[ ] components/signal_farmer/CMakeLists.txt
[ ] components/signal_farmer/include/sf_types.h
[ ] components/signal_farmer/include/sf_state.h
[ ] components/signal_farmer/include/sf_rewards.h
[ ] components/signal_farmer/include/sf_upgrades.h
[ ] components/signal_farmer/include/sf_tiers.h
[ ] components/signal_farmer/sf_state.c
[ ] components/signal_farmer/sf_rewards.c
[ ] components/signal_farmer/sf_upgrades.c
[ ] components/signal_farmer/sf_tiers.c
[ ] components/display/screen_farm_main.c
[ ] components/display/screen_farm_upgrades.c
[ ] components/display/screen_farm_tiers.c
```

---

## Testing Strategy

### Unit Tests (on host)
- State serialization/deserialization
- Reward calculation for known device types
- Upgrade cost calculation
- Multiplier stacking

### Integration Tests (on device)
- BLE scan → reward flow
- Upgrade purchase → multiplier update
- Tier unlock flow
- Offline earnings calculation

### Balance Testing
- Time to first tier unlock
- Cycles per hour in different environments
- Rare device find rates
- Prestige timing
