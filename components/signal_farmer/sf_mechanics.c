#include "sf_mechanics.h"
#include "sf_balance.h"
#include "sf_state.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "sf_mechanics";

// =============================================================================
// INTERNAL STATE
// =============================================================================

// Signal capacity tracking
static uint32_t s_processed_this_sec = 0;
static uint32_t s_dropped_this_sec = 0;
static uint32_t s_total_processed = 0;
static uint32_t s_total_dropped = 0;
static uint32_t s_last_second = 0;

// Rolling window for signals (10 second window for UI display)
#define SIGNAL_WINDOW_BUCKETS 10
static uint32_t s_signal_buckets[SIGNAL_WINDOW_BUCKETS] = {0};
static uint8_t s_signal_bucket_idx = 0;
static uint32_t s_signal_bucket_time = 0;

// Dedup tracking (simple ring buffer of recent devices)
#define DEDUP_CACHE_SIZE 64

typedef struct {
    uint8_t hash[8];
    uint32_t timestamp;
} dedup_entry_t;

static dedup_entry_t s_dedup_cache[DEDUP_CACHE_SIZE];
static uint8_t s_dedup_head = 0;
static bool s_initialized = false;

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

static uint32_t get_timestamp_sec(void) {
    return (uint32_t)(esp_timer_get_time() / 1000000ULL);
}

// =============================================================================
// UPGRADE LEVEL ACCESS
// =============================================================================

uint8_t sf_get_antenna_level(void) {
    // Sum all antenna upgrades across unlocked tiers
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) return 0;

    uint8_t total = 0;
    for (uint8_t tier = 0; tier < SF_MAX_TIERS; tier++) {
        if (!state->tier_unlocked[tier]) continue;
        // Category 0 = Antenna, all 3 slots
        for (uint8_t slot = 0; slot < 3; slot++) {
            uint8_t index = (tier * 12) + (0 * 3) + slot;
            if (index < (SF_MAX_TIERS * UPGRADE_CAT_COUNT * 3)) {
                total += state->upgrade_levels[index];
            }
        }
    }

    // Clamp to max
    if (total > SF_MAX_ANTENNA_LEVEL) total = SF_MAX_ANTENNA_LEVEL;
    return total;
}

uint8_t sf_get_processor_level(void) {
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) return 0;

    uint8_t total = 0;
    for (uint8_t tier = 0; tier < SF_MAX_TIERS; tier++) {
        if (!state->tier_unlocked[tier]) continue;
        // Category 1 = Processing, all 3 slots
        for (uint8_t slot = 0; slot < 3; slot++) {
            uint8_t index = (tier * 12) + (1 * 3) + slot;
            if (index < (SF_MAX_TIERS * UPGRADE_CAT_COUNT * 3)) {
                total += state->upgrade_levels[index];
            }
        }
    }

    if (total > SF_MAX_PROCESSOR_LEVEL) total = SF_MAX_PROCESSOR_LEVEL;
    return total;
}

uint8_t sf_get_storage_level(void) {
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) return 0;

    uint8_t total = 0;
    for (uint8_t tier = 0; tier < SF_MAX_TIERS; tier++) {
        if (!state->tier_unlocked[tier]) continue;
        // Category 2 = Storage, all 3 slots
        for (uint8_t slot = 0; slot < 3; slot++) {
            uint8_t index = (tier * 12) + (2 * 3) + slot;
            if (index < (SF_MAX_TIERS * UPGRADE_CAT_COUNT * 3)) {
                total += state->upgrade_levels[index];
            }
        }
    }

    if (total > SF_MAX_STORAGE_LEVEL) total = SF_MAX_STORAGE_LEVEL;
    return total;
}

// =============================================================================
// RSSI THRESHOLD (Range)
// =============================================================================

int8_t sf_get_rssi_threshold(void) {
    // Start with base threshold (tiers only unlock upgrades, don't affect RSSI directly)
    int8_t threshold = SF_BASE_RSSI_THRESHOLD;

    // Apply antenna upgrade bonus: each level reduces threshold by 1dB
    // (more negative = detecting weaker signals = better range)
    uint8_t antenna_level = sf_get_antenna_level();
    threshold -= antenna_level;

    // Clamp to minimum (don't go below -100 dBm)
    if (threshold < SF_MIN_RSSI_THRESHOLD) {
        threshold = SF_MIN_RSSI_THRESHOLD;
    }

    return threshold;
}

bool sf_is_signal_in_range(int8_t rssi) {
    return rssi >= sf_get_rssi_threshold();
}

// =============================================================================
// TIER CYCLE MULTIPLIER
// =============================================================================

float sf_get_tier_cycle_multiplier(void) {
    // Get highest unlocked tier to determine cycle multiplier
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        return 1.0f;  // No bonus if no state
    }

    // Find highest unlocked tier (scan backwards from tier 7)
    for (int tier = SF_MAX_TIERS - 1; tier >= 0; tier--) {
        if (state->tier_unlocked[tier]) {
            // Found highest unlocked tier, use its multiplier
            switch (tier) {
                case 7: return SF_TIER8_CYCLE_MULT;  // Tier 8 (index 7): 1.5x
                case 6: return SF_TIER7_CYCLE_MULT;  // Tier 7 (index 6): 1.25x
                default: return 1.0f;                 // Tiers 1-6: no bonus
            }
        }
    }

    return 1.0f;  // Default: no bonus
}

// =============================================================================
// SIGNAL CAPACITY (Throughput)
// =============================================================================

uint32_t sf_get_signal_capacity(void) {
    uint32_t capacity = SF_BASE_SIGNALS_PER_SEC;
    uint8_t proc_level = sf_get_processor_level();

    capacity += (proc_level * SF_SIGNALS_PER_PROC_LEVEL);

    if (capacity > SF_MAX_SIGNALS_PER_SEC) {
        capacity = SF_MAX_SIGNALS_PER_SEC;
    }

    return capacity;
}

bool sf_try_process_signal(void) {
    uint32_t now = get_timestamp_sec();

    // Reset counters on new second
    if (now != s_last_second) {
        s_processed_this_sec = 0;
        s_dropped_this_sec = 0;
        s_last_second = now;

        // Advance rolling window bucket
        if (s_signal_bucket_time == 0) {
            s_signal_bucket_time = now;
        }
        if (now != s_signal_bucket_time) {
            s_signal_bucket_idx = (s_signal_bucket_idx + 1) % SIGNAL_WINDOW_BUCKETS;
            s_signal_buckets[s_signal_bucket_idx] = 0;
            s_signal_bucket_time = now;
        }
    }

    uint32_t capacity = sf_get_signal_capacity();

    if (s_processed_this_sec >= capacity) {
        // Over capacity - drop signal
        s_dropped_this_sec++;
        s_total_dropped++;
        return false;
    }

    s_processed_this_sec++;
    s_total_processed++;

    // Track in rolling window
    s_signal_buckets[s_signal_bucket_idx]++;

    return true;
}

// Get signals processed in last 10 seconds (rolling window)
uint32_t sf_get_signals_in_window(void) {
    uint32_t total = 0;
    for (int i = 0; i < SIGNAL_WINDOW_BUCKETS; i++) {
        total += s_signal_buckets[i];
    }
    return total;
}

void sf_get_signal_stats(sf_signal_stats_t *stats) {
    if (stats == NULL) return;

    // Check for second rollover
    uint32_t now = get_timestamp_sec();
    if (now != s_last_second) {
        s_processed_this_sec = 0;
        s_dropped_this_sec = 0;
        s_last_second = now;
    }

    stats->capacity = sf_get_signal_capacity();
    stats->processed_this_sec = s_processed_this_sec;
    stats->dropped_this_sec = s_dropped_this_sec;
    stats->total_processed = s_total_processed;
    stats->total_dropped = s_total_dropped;
}

void sf_reset_second_counters(void) {
    s_processed_this_sec = 0;
    s_dropped_this_sec = 0;
    s_last_second = get_timestamp_sec();
}

// =============================================================================
// DEDUP WINDOW
// =============================================================================

uint32_t sf_get_dedup_window(void) {
    // Start at base cooldown, reduce by 10s per storage upgrade level
    uint8_t storage_level = sf_get_storage_level();
    int32_t window = SF_BASE_DEDUP_WINDOW_SEC - (storage_level * SF_DEDUP_REDUCTION_PER_LVL);

    // Clamp to minimum
    if (window < SF_MIN_DEDUP_WINDOW_SEC) {
        window = SF_MIN_DEDUP_WINDOW_SEC;
    }

    return (uint32_t)window;
}

bool sf_can_reward_device(const uint8_t hash[8]) {
    if (hash == NULL) return false;

    uint32_t now = get_timestamp_sec();
    uint32_t window = sf_get_dedup_window();

    // Search cache for this device
    for (int i = 0; i < DEDUP_CACHE_SIZE; i++) {
        if (memcmp(s_dedup_cache[i].hash, hash, 8) == 0) {
            // Found - check if cooldown expired
            if ((now - s_dedup_cache[i].timestamp) < window) {
                return false;  // Still in cooldown
            }
            // Cooldown expired, can reward again
            return true;
        }
    }

    // Not in cache - first time seeing this device (or cache evicted)
    return true;
}

void sf_mark_device_rewarded(const uint8_t hash[8]) {
    if (hash == NULL) return;

    uint32_t now = get_timestamp_sec();

    // Check if already in cache
    for (int i = 0; i < DEDUP_CACHE_SIZE; i++) {
        if (memcmp(s_dedup_cache[i].hash, hash, 8) == 0) {
            // Update timestamp
            s_dedup_cache[i].timestamp = now;
            return;
        }
    }

    // Not in cache - add at head position
    memcpy(s_dedup_cache[s_dedup_head].hash, hash, 8);
    s_dedup_cache[s_dedup_head].timestamp = now;

    s_dedup_head = (s_dedup_head + 1) % DEDUP_CACHE_SIZE;
}

// =============================================================================
// REWARD HELPERS
// =============================================================================

float sf_get_rssi_multiplier(int8_t rssi) {
    if (rssi >= SF_RSSI_VERY_CLOSE) return SF_RSSI_VERY_CLOSE_MULT;
    if (rssi >= SF_RSSI_CLOSE)      return SF_RSSI_CLOSE_MULT;
    if (rssi >= SF_RSSI_NEAR)       return SF_RSSI_NEAR_MULT;
    if (rssi >= SF_RSSI_MEDIUM)     return SF_RSSI_MEDIUM_MULT;
    if (rssi >= SF_RSSI_FAR)        return SF_RSSI_FAR_MULT;
    return SF_RSSI_VERY_FAR_MULT;
}

// =============================================================================
// BEACON HANDLING
// =============================================================================

bool sf_are_beacons_enabled(void) {
    // TODO: Tie to beacon decoder upgrade
    return SF_BEACONS_ENABLED_DEFAULT;
}

float sf_get_beacon_reward(void) {
    return SF_CYCLES_PER_BEACON;
}

// =============================================================================
// INITIALIZATION
// =============================================================================

void sf_mechanics_init(void) {
    if (s_initialized) return;

    // Clear dedup cache
    memset(s_dedup_cache, 0, sizeof(s_dedup_cache));
    s_dedup_head = 0;

    // Reset counters
    s_processed_this_sec = 0;
    s_dropped_this_sec = 0;
    s_total_processed = 0;
    s_total_dropped = 0;
    s_last_second = get_timestamp_sec();

    s_initialized = true;

    ESP_LOGI(TAG, "Mechanics initialized: RSSI threshold=%d dBm, capacity=%lu/sec",
             sf_get_rssi_threshold(), sf_get_signal_capacity());
}

