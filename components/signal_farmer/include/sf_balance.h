#pragma once

/**
 * Signal Farmer - Balance Configuration
 *
 * All tuning constants in one place for easy balancing.
 * Adjust these values to tune game progression and feel.
 */

// =============================================================================
// ANTENNA UPGRADES - RSSI Threshold (Range)
// =============================================================================

// RSSI threshold is purely upgrade-driven (tiers only unlock new upgrades)
// Base threshold + antenna upgrades determine range
// Lower (more negative) = better range, more devices visible
//
// Each antenna upgrade level = -1 dBm (detect weaker signals)

#define SF_BASE_RSSI_THRESHOLD      -50     // Starting threshold (close range only)
#define SF_MIN_RSSI_THRESHOLD       -100    // Minimum possible (max upgrades)
#define SF_MAX_ANTENNA_LEVEL        50      // Max total antenna upgrade levels across all tiers

// =============================================================================
// PROCESSOR UPGRADES - Signal Capacity (Throughput)
// =============================================================================

// Base signals per second capacity
// Signals beyond this are "dropped" (no reward)
#define SF_BASE_SIGNALS_PER_SEC     5

// Additional capacity per processor level
#define SF_SIGNALS_PER_PROC_LEVEL   5

// Maximum signals per second (theoretical max with all upgrades)
#define SF_MAX_SIGNALS_PER_SEC      100

// Maximum processor level
#define SF_MAX_PROCESSOR_LEVEL      5

// =============================================================================
// TIER PROCESSING SPEED MULTIPLIERS
// =============================================================================

// Late-game tiers get processing speed bonuses that multiply cycle earnings
// Applied as a global multiplier based on highest unlocked tier
#define SF_TIER7_CYCLE_MULT         1.25f   // The Lattice: +25% cycles
#define SF_TIER8_CYCLE_MULT         1.5f    // The Omninet: +50% cycles

// =============================================================================
// STORAGE UPGRADES - Dedup Window Reduction
// =============================================================================

// Base rare find multiplier (1.0 = no bonus)
#define SF_BASE_RARE_MULT           1.0f

// Rare find bonus per storage level (additive)
// 0.10 = +10% chance to upgrade rarity
#define SF_RARE_PER_STORAGE_LEVEL   0.10f

// Maximum storage level
#define SF_MAX_STORAGE_LEVEL        5

// =============================================================================
// DEDUP WINDOW - How often same device can reward
// =============================================================================

// Base cooldown in seconds before same device rewards again
#define SF_BASE_DEDUP_WINDOW_SEC    60

// Reduction per upgrade level (seconds)
#define SF_DEDUP_REDUCTION_PER_LVL  10

// Minimum dedup window (fastest possible re-reward)
#define SF_MIN_DEDUP_WINDOW_SEC     5

// =============================================================================
// CYCLE REWARDS BY RARITY
// =============================================================================

// Base cycles per rarity tier (before multipliers)
#define SF_CYCLES_COMMON            2
#define SF_CYCLES_UNCOMMON          15
#define SF_CYCLES_RARE              75
#define SF_CYCLES_EPIC              250
#define SF_CYCLES_LEGENDARY         1000

// First discovery multiplier
#define SF_FIRST_DISCOVERY_MULT     10.0f

// =============================================================================
// BEACON REWARDS (when unlocked)
// =============================================================================

// Cycles per beacon detection (very small but constant)
#define SF_CYCLES_PER_BEACON        0.2f

// Whether beacons are enabled by default (false = need upgrade)
#define SF_BEACONS_ENABLED_DEFAULT  false

// =============================================================================
// RSSI PROXIMITY MULTIPLIERS
// =============================================================================

// RSSI ranges and their reward multipliers
// Closer = higher multiplier
#define SF_RSSI_VERY_CLOSE          -40     // >= this
#define SF_RSSI_VERY_CLOSE_MULT     3.0f

#define SF_RSSI_CLOSE               -50
#define SF_RSSI_CLOSE_MULT          2.5f

#define SF_RSSI_NEAR                -60
#define SF_RSSI_NEAR_MULT           2.0f

#define SF_RSSI_MEDIUM              -70
#define SF_RSSI_MEDIUM_MULT         1.5f

#define SF_RSSI_FAR                 -80
#define SF_RSSI_FAR_MULT            1.0f

#define SF_RSSI_VERY_FAR_MULT       0.5f    // < -80

// =============================================================================
// UPGRADE COSTS
// =============================================================================

// Cost scaling formula: base_cost * (cost_mult ^ (level - 1))
// Set to 3.0 to achieve 1:3:9 ratio within each slot
// Level 1: base × 1 = base
// Level 2: base × 3 = 3×base
// Level 3: base × 9 = 9×base
#define SF_COST_MULTIPLIER          3.0f

// Antenna upgrade costs (cycles)
// Base cost for Tier 1, Slot 0, Level 1
// Designed to give ~2K total per slot with 1:3:9 ratio (154 + 462 + 1,386 = 2,002)
#define SF_ANTENNA_BASE_COST        154

// Processor upgrade costs (cycles)
// Slightly higher base cost than antenna for variety
#define SF_PROCESSOR_BASE_COST      205

// Storage upgrade costs (ghosts)
// Base cost in ghosts for storage upgrades
#define SF_STORAGE_BASE_COST_GHOSTS 10

// =============================================================================
// GHOST DROP RATES
// =============================================================================

// Base ghost drop chance by rarity (0.0 - 1.0)
// Reduced drop rates to make ghosts more valuable
#define SF_GHOST_CHANCE_COMMON      0.0f
#define SF_GHOST_CHANCE_UNCOMMON    0.02f   // 2% (was 5%)
#define SF_GHOST_CHANCE_RARE        0.10f   // 10% (was 20%)
#define SF_GHOST_CHANCE_EPIC        0.35f   // 35% (was 50%)
#define SF_GHOST_CHANCE_LEGENDARY   1.00f   // 100%

// Ghosts dropped when successful
#define SF_GHOSTS_COMMON            0
#define SF_GHOSTS_UNCOMMON          1
#define SF_GHOSTS_RARE              1       // was 2
#define SF_GHOSTS_EPIC              3       // was 5
#define SF_GHOSTS_LEGENDARY         10      // was 20

// =============================================================================
// OFFLINE / IDLE EARNINGS
// =============================================================================

// Base offline earning rate (fraction of active rate)
#define SF_OFFLINE_BASE_RATE        0.25f   // 25% of active

// Maximum offline hours to accumulate
#define SF_OFFLINE_MAX_HOURS        8

// Bonus per background upgrade level
#define SF_OFFLINE_BONUS_PER_LEVEL  0.15f   // +15% per level

// =============================================================================
// TIER UNLOCK COSTS
// =============================================================================

// Increased tier costs for longer progression
#define SF_TIER2_UNLOCK_CYCLES      15000    // was 5000
#define SF_TIER3_UNLOCK_CYCLES      150000   // was 50000
#define SF_TIER4_UNLOCK_CYCLES      1500000  // was 500000

// =============================================================================
// DISPLAY / UI TUNING
// =============================================================================

// How often to update CPS display (ms)
#define SF_CPS_UPDATE_INTERVAL_MS   500

// Rolling window for CPS calculation (seconds) - shorter = more responsive
#define SF_CPS_WINDOW_SEC           10

// Throttle for signal stats display (ms)
#define SF_STATS_UPDATE_INTERVAL_MS 250

