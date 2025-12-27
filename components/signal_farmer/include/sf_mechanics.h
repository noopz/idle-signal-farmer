#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "sf_types.h"

/**
 * Signal Farmer - Core Game Mechanics
 *
 * Handles the fundamental game systems:
 * - RSSI threshold (antenna upgrades)
 * - Signal capacity (processor upgrades)
 * - Dedup window (reprocessing same devices)
 * - Reward calculations
 */

// =============================================================================
// UPGRADE LEVEL ACCESS
// =============================================================================

/**
 * Get current antenna upgrade level (0 = none, max = SF_MAX_ANTENNA_LEVEL)
 */
uint8_t sf_get_antenna_level(void);

/**
 * Get current processor upgrade level
 */
uint8_t sf_get_processor_level(void);

/**
 * Get current storage upgrade level
 */
uint8_t sf_get_storage_level(void);

// =============================================================================
// RSSI THRESHOLD (Range)
// =============================================================================

/**
 * Get current RSSI threshold based on antenna level.
 * Signals weaker than this (more negative) are ignored.
 *
 * @return RSSI threshold in dBm (e.g., -50, -66, -82)
 */
int8_t sf_get_rssi_threshold(void);

/**
 * Check if a signal is within detectable range.
 *
 * @param rssi Signal strength in dBm
 * @return true if signal is strong enough to detect
 */
bool sf_is_signal_in_range(int8_t rssi);

// =============================================================================
// TIER CYCLE MULTIPLIER
// =============================================================================

/**
 * Get the cycle multiplier for the current tier.
 * Late-game tiers (7-8) provide processing speed bonuses.
 *
 * @return Multiplier (1.0 = no bonus, 1.25 = Tier 7, 1.5 = Tier 8)
 */
float sf_get_tier_cycle_multiplier(void);

// =============================================================================
// SIGNAL CAPACITY (Throughput)
// =============================================================================

/**
 * Get current signals-per-second capacity based on processor level.
 *
 * @return Maximum signals that can be processed per second
 */
uint32_t sf_get_signal_capacity(void);

/**
 * Try to process a signal. Returns false if capacity exceeded.
 * Call this for each signal; it tracks rate internally.
 *
 * @return true if signal can be processed, false if dropped
 */
bool sf_try_process_signal(void);

/**
 * Get current signal processing stats.
 */
typedef struct {
    uint32_t capacity;          // Max signals/sec
    uint32_t processed_this_sec; // Signals processed in current second
    uint32_t dropped_this_sec;  // Signals dropped in current second
    uint32_t total_processed;   // Lifetime processed
    uint32_t total_dropped;     // Lifetime dropped
} sf_signal_stats_t;

void sf_get_signal_stats(sf_signal_stats_t *stats);

/**
 * Get signals processed in the last 10 seconds (rolling window).
 * This is the value displayed in the UI.
 */
uint32_t sf_get_signals_in_window(void);

/**
 * Reset per-second counters (called internally each second)
 */
void sf_reset_second_counters(void);

// =============================================================================
// DEDUP WINDOW
// =============================================================================

/**
 * Get current dedup window in seconds.
 * Same device won't reward again until this time passes.
 */
uint32_t sf_get_dedup_window(void);

/**
 * Check if a device can be rewarded (not in dedup cooldown).
 *
 * @param hash 8-byte device fingerprint hash
 * @return true if device can be rewarded
 */
bool sf_can_reward_device(const uint8_t hash[8]);

/**
 * Mark a device as recently rewarded (starts dedup cooldown).
 *
 * @param hash 8-byte device fingerprint hash
 */
void sf_mark_device_rewarded(const uint8_t hash[8]);

// =============================================================================
// REWARD HELPERS (main reward calc is in sf_rewards.h)
// =============================================================================

/**
 * Get RSSI proximity multiplier.
 */
float sf_get_rssi_multiplier(int8_t rssi);

// =============================================================================
// BEACON HANDLING
// =============================================================================

/**
 * Check if beacon rewards are unlocked.
 */
bool sf_are_beacons_enabled(void);

/**
 * Get cycles reward for a beacon detection.
 */
float sf_get_beacon_reward(void);

// =============================================================================
// INITIALIZATION
// =============================================================================

/**
 * Initialize game mechanics (call after sf_state_init).
 */
void sf_mechanics_init(void);

