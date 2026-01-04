/**
 * Signal Farmer - Game Balance Constants
 *
 * Generated from BLE log analysis (51,067 signals over 57 minutes)
 * Target: 8 hours total playtime to unlock all 8 tiers
 *
 * Base earning rate: 1.85M cycles/hour
 * With first discoveries: 2.17M cycles/hour (early game)
 */

#ifndef SIGNAL_FARMER_CONSTANTS_H
#define SIGNAL_FARMER_CONSTANTS_H

#include <stdint.h>

// ============================================================================
// TIER SYSTEM
// ============================================================================

#define NUM_TIERS 8

/**
 * Tier unlock costs (Cycles)
 *
 * Progression time (estimated):
 *   Tier 1 → 2: 30 min
 *   Tier 2 → 3: 45 min
 *   Tier 3 → 4: 75 min (1.25 hours)
 *   Tier 4 → 5: 90 min (1.5 hours)
 *   Tier 5 → 6: 90 min (1.5 hours)
 *   Tier 6 → 7: 90 min (1.5 hours)
 *   Tier 7 → 8: 60 min (1 hour)
 */
static const uint32_t TIER_UNLOCK_CYCLES[NUM_TIERS] = {
    0,           // Tier 1: The Squat
    10000,       // Tier 2: The Node (10K)
    75000,       // Tier 3: The Subnet (75K)
    600000,      // Tier 4: The Mesh (600K)
    4000000,     // Tier 5: The Grid (4M)
    15000000,    // Tier 6: The Nexus (15M)
    50000000,    // Tier 7: The Lattice (50M)
    150000000,   // Tier 8: The Omninet (150M)
};

/**
 * Tier unlock costs (Ghosts)
 *
 * Ghost earning rate: ~195 Φ/hour (busy area with rare devices)
 * Total Ghosts needed: 1,750 Φ
 */
static const uint16_t TIER_UNLOCK_GHOSTS[NUM_TIERS] = {
    0,      // Tier 1
    0,      // Tier 2
    0,      // Tier 3
    0,      // Tier 4
    50,     // Tier 5 (~15 min farming)
    200,    // Tier 6 (~1 hour farming)
    500,    // Tier 7 (~2.5 hours farming)
    1000,   // Tier 8 (~5 hours farming)
};

/**
 * RSSI thresholds (dBm)
 *
 * Determines which signals are visible based on antenna sensitivity.
 * Lower (more negative) = better antenna, more signals visible.
 *
 * Signal visibility by tier:
 *   -70: 24.4% of signals
 *   -80: 42.7% of signals
 *   -85: 61.5% of signals
 *   -90: 79.8% of signals
 *   -95: 90.0% of signals
 *  -100: 100.0% of signals
 */
static const int8_t TIER_RSSI_THRESHOLD[NUM_TIERS] = {
    -70,   // Tier 1: Only close signals
    -80,   // Tier 2: Medium range
    -85,   // Tier 3: Good range
    -90,   // Tier 4: Wide coverage
    -95,   // Tier 5: Near-total coverage
    -100,  // Tier 6: All signals
    -100,  // Tier 7: All signals
    -100,  // Tier 8: All signals
};

/**
 * Processor speed multipliers
 *
 * Late-game tiers gain processing speed bonus.
 * Allows handling more signals per second.
 */
static const float TIER_PROCESSOR_MULT[NUM_TIERS] = {
    1.0f,   // Tier 1: Base speed
    1.0f,   // Tier 2: Base speed
    1.0f,   // Tier 3: Base speed
    1.0f,   // Tier 4: Base speed
    1.0f,   // Tier 5: Base speed
    1.0f,   // Tier 6: Base speed
    1.25f,  // Tier 7: 25% speed boost
    1.5f,   // Tier 8: 50% speed boost
};

/**
 * Tier names (for UI)
 */
static const char* TIER_NAMES[NUM_TIERS] = {
    "The Squat",
    "The Node",
    "The Subnet",
    "The Mesh",
    "The Grid",
    "The Nexus",
    "The Lattice",
    "The Omninet",
};

// ============================================================================
// UPGRADE SYSTEM
// ============================================================================

#define NUM_UPGRADE_CATEGORIES 3  // Antenna, Processor, Decoder
#define NUM_UPGRADE_LEVELS 3      // Level 1, 2, 3

/**
 * Upgrade base costs per tier
 *
 * Each tier has 3 categories × 3 levels = 9 total upgrades
 * Cost multipliers: Level 1 = 1x, Level 2 = 3x, Level 3 = 9x
 *
 * Total cost per category = base × (1 + 3 + 9) = base × 13
 * Total cost per tier = base × 13 × 3 categories = base × 39
 */
static const uint32_t TIER_UPGRADE_BASE[NUM_TIERS] = {
    154,        // Tier 1: Total 6K cycles for all upgrades
    1000,       // Tier 2: Total 39K cycles
    8077,       // Tier 3: Total 315K cycles
    52308,      // Tier 4: Total 2.04M cycles
    169231,     // Tier 5: Total 6.6M cycles
    538462,     // Tier 6: Total 21M cycles
    1538462,    // Tier 7: Total 60M cycles
    0,          // Tier 8: No upgrades (endgame)
};

/**
 * Upgrade cost multipliers
 */
static const uint8_t UPGRADE_LEVEL_MULT[NUM_UPGRADE_LEVELS] = {
    1,   // Level 1: Base cost
    3,   // Level 2: 3× base
    9,   // Level 3: 9× base
};

/**
 * Upgrade category names (for UI)
 */
static const char* UPGRADE_CATEGORY_NAMES[NUM_UPGRADE_CATEGORIES] = {
    "Antenna",      // Expands RSSI range
    "Processor",    // Increases scan speed
    "Decoder",      // Boosts cycle yield
};

// ============================================================================
// RARITY & REWARDS
// ============================================================================

#define NUM_RARITIES 5

typedef enum {
    RARITY_COMMON = 0,
    RARITY_UNCOMMON,
    RARITY_RARE,
    RARITY_EPIC,
    RARITY_LEGENDARY,
} rarity_t;

/**
 * Base cycle rewards by rarity
 *
 * Actual reward is modified by:
 * - First discovery bonus (×20)
 * - RSSI proximity multiplier (0.5× to 3.0×)
 * - Decoder upgrades (+5% to +120%)
 */
static const uint16_t RARITY_CYCLES[NUM_RARITIES] = {
    6,      // Common
    45,     // Uncommon
    150,    // Rare
    600,    // Epic
    1500,   // Legendary
};

/**
 * Ghost drop chances (percentage)
 *
 * Common: Never drops ghosts
 * Uncommon: 5% chance for 1 ghost
 * Rare: 25% chance for 1 ghost
 * Epic: Always drops 2 ghosts
 * Legendary: Always drops 5 ghosts
 */
static const uint8_t RARITY_GHOST_CHANCE[NUM_RARITIES] = {
    0,    // Common: 0%
    5,    // Uncommon: 5%
    25,   // Rare: 25%
    100,  // Epic: 100%
    100,  // Legendary: 100%
};

static const uint8_t RARITY_GHOST_COUNT[NUM_RARITIES] = {
    0,   // Common: 0
    1,   // Uncommon: 1
    1,   // Rare: 1
    2,   // Epic: 2
    5,   // Legendary: 5
};

/**
 * Expected frequency (from BLE log analysis)
 */
static const uint8_t RARITY_FREQUENCY_PCT[NUM_RARITIES] = {
    77,   // Common: 76.7%
    13,   // Uncommon: 13.1%
    8,    // Rare: 8.3%
    2,    // Epic: 1.9%
    0,    // Legendary: <0.1%
};

// ============================================================================
// BONUSES & MULTIPLIERS
// ============================================================================

/**
 * First discovery bonus
 *
 * When you discover a unique device for the first time,
 * multiply the base reward by this value.
 */
#define FIRST_DISCOVERY_MULT 20

/**
 * RSSI proximity multipliers
 *
 * Closer signals (higher RSSI) are worth more cycles.
 *
 * Example:
 *   Device at -45 dBm (very close): 3.0× reward
 *   Device at -75 dBm (medium): 1.5× reward
 *   Device at -95 dBm (weak): 0.5× reward
 */
static const struct {
    int8_t rssi_threshold;
    float multiplier;
} RSSI_PROXIMITY_MULT[] = {
    { -40, 3.0f },   // Right next to it!
    { -50, 2.5f },   // Very close
    { -60, 2.0f },   // Close
    { -70, 1.5f },   // Nearby
    { -80, 1.0f },   // Normal
    { -100, 0.5f },  // Weak signal
};

#define NUM_RSSI_PROXIMITY_TIERS 6

/**
 * Discovery bonus decay
 *
 * In early game, many signals are first discoveries → high bonus
 * In late game, you've seen most devices → low bonus
 *
 * This is calculated dynamically based on:
 *   discovery_rate = new_devices / total_signals
 *   avg_multiplier = 1.0 + (discovery_rate × (FIRST_DISCOVERY_MULT - 1))
 *
 * Expected values:
 *   Early game (Tiers 1-3): +18% from discoveries
 *   Mid game (Tiers 4-5): +10% from discoveries
 *   Late game (Tiers 6-8): +2% from discoveries
 */

// ============================================================================
// EARNING RATES (Reference Values)
// ============================================================================

/**
 * Base signal rate: 14.9 signals/second (in busy area)
 *
 * This is derived from real BLE log data and represents
 * a typical urban environment with many BLE devices.
 */
#define BASE_SIGNAL_RATE 14.9f  // signals/sec

/**
 * Expected earning rates by tier (cycles/hour)
 *
 * These are reference values for balancing.
 * Actual earning depends on signal environment.
 */
static const uint32_t TIER_EARNING_RATE[NUM_TIERS] = {
    531585,    // Tier 1: 532K/hr (24% visibility, high discovery bonus)
    930274,    // Tier 2: 930K/hr (43% visibility, high discovery bonus)
    1339856,   // Tier 3: 1.34M/hr (62% visibility, high discovery bonus)
    1620678,   // Tier 4: 1.62M/hr (80% visibility, medium discovery bonus)
    1827832,   // Tier 5: 1.83M/hr (90% visibility, medium discovery bonus)
    1883221,   // Tier 6: 1.88M/hr (100% visibility, low discovery bonus)
    2354026,   // Tier 7: 2.35M/hr (100% visibility, 1.25× processor)
    2824831,   // Tier 8: 2.82M/hr (100% visibility, 1.5× processor)
};

/**
 * Expected ghost earning rate: 195 Φ/hour (busy area)
 *
 * Based on rarity distribution and drop rates:
 *   Uncommon: 13% × 5% × 1 ghost = ~40 Φ/hr
 *   Rare: 8% × 25% × 1 ghost = ~50 Φ/hr
 *   Epic: 2% × 100% × 2 ghosts = ~100 Φ/hr
 *   Legendary: <1% × 100% × 5 ghosts = ~5 Φ/hr
 */
#define EXPECTED_GHOST_RATE 195  // ghosts/hour

// ============================================================================
// PRESTIGE SYSTEM (Optional)
// ============================================================================

/**
 * CRED earning formula
 *
 * When player prestiges ("Goes Dark"), they earn CRED based on
 * total lifetime cycles earned.
 *
 * Formula: cred = floor((log10(total_cycles) - 5)²)
 *
 * Examples:
 *   1M cycles → log10(1M) = 6 → (6-5)² = 1 CRED
 *   10M cycles → log10(10M) = 7 → (7-5)² = 4 CRED
 *   100M cycles → log10(100M) = 8 → (8-5)² = 9 CRED
 *   1B cycles → log10(1B) = 9 → (9-5)² = 16 CRED
 */
#define PRESTIGE_LOG_OFFSET 5

/**
 * CRED permanent upgrade costs
 */
#define PRESTIGE_QUICK_START_COST 5       // Start with 10K cycles
#define PRESTIGE_SIGNAL_BOOST_COST 10     // +10% all cycle earnings
#define PRESTIGE_GHOST_HUNTER_COST 15     // +25% ghost find rate
#define PRESTIGE_EXPLOIT_MASTER_COST 25   // +50% exploit find rate
#define PRESTIGE_TIER_SKIP_COST 50        // Start at Tier 2
#define PRESTIGE_AUTO_SCAN_COST 100       // Background scanning with screen off

// ============================================================================
// BALANCING TARGETS
// ============================================================================

/**
 * Target playtime: 8 hours to unlock all 8 tiers
 *
 * Time breakdown:
 *   0:00 - 1:15  Early game (Tiers 1-3) - Fast unlocks
 *   1:15 - 4:00  Mid game (Tiers 4-5) - Steady progression
 *   4:00 - 8:00  Late game (Tiers 6-8) - Long grinds, Ghost-gated
 */
#define TARGET_TOTAL_HOURS 8.0f

/**
 * Within-tier budget allocation
 *
 * 60% of cycles earned in a tier go to upgrades
 * 40% must be saved for next tier unlock
 */
#define TIER_UPGRADE_BUDGET_PCT 0.60f
#define TIER_SAVE_BUDGET_PCT 0.40f

#endif // SIGNAL_FARMER_CONSTANTS_H
