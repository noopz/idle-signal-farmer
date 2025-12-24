#include "sf_state.h"
#include "sf_upgrades.h"
#include "sf_tiers.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <string.h>
#include <time.h>
#include <inttypes.h>

static const char *TAG = "sf_state";

// NVS configuration
#define NVS_NAMESPACE "signal_farm"
#define NVS_KEY_STATE "game_state"
#define SAVE_VERSION 1

// Game state storage (static allocation)
static sf_game_state_t s_game_state;
static bool s_initialized = false;
static SemaphoreHandle_t s_state_mutex = NULL;

// Dirty flag for event-driven UI updates
static bool s_dirty = false;

// ============================================================================
// INTERNAL HELPERS
// ============================================================================

// Get current timestamp (seconds since boot)
static uint32_t get_timestamp(void) {
    return (uint32_t)(esp_timer_get_time() / 1000000ULL);
}

// Initialize state to defaults (new game)
static void init_default_state(void) {
    memset(&s_game_state, 0, sizeof(sf_game_state_t));

    // Set version
    s_game_state.save_version = SAVE_VERSION;

    // Initialize resources to zero
    s_game_state.resources.cycles = 0;
    s_game_state.resources.ghosts = 0;
    s_game_state.resources.exploits = 0;
    s_game_state.resources.cred = 0;
    s_game_state.lifetime_cycles = 0;

    // Start at tier 0
    s_game_state.current_tier = 0;
    s_game_state.tier_unlocked[0] = true;  // First tier is unlocked
    for (uint8_t i = 1; i < 8; i++) {
        s_game_state.tier_unlocked[i] = false;
    }

    // Zero upgrade levels
    memset(s_game_state.upgrade_levels, 0, sizeof(s_game_state.upgrade_levels));

    // Initialize discovery tracking
    s_game_state.discovery_count = 0;
    memset(s_game_state.discoveries, 0, sizeof(s_game_state.discoveries));

    // Initialize statistics
    s_game_state.total_scans = 0;
    s_game_state.total_devices_seen = 0;
    s_game_state.unique_manufacturers = 0;
    s_game_state.unique_service_uuids = 0;
    s_game_state.rarities_found = 0;

    // Initialize streak tracking
    s_game_state.last_discovery_time = 0;
    s_game_state.current_streak = 0;

    // Initialize timestamps
    s_game_state.last_save_time = get_timestamp();
    s_game_state.last_active_time = get_timestamp();

    ESP_LOGI(TAG, "Initialized default game state");
}

// Lock state mutex
static inline void lock_state(void) {
    if (s_state_mutex != NULL) {
        xSemaphoreTake(s_state_mutex, portMAX_DELAY);
    }
}

// Unlock state mutex
static inline void unlock_state(void) {
    if (s_state_mutex != NULL) {
        xSemaphoreGive(s_state_mutex);
    }
}

// ============================================================================
// PUBLIC API: INITIALIZATION & PERSISTENCE
// ============================================================================

esp_err_t sf_state_init(void) {
    if (s_initialized) {
        ESP_LOGW(TAG, "State already initialized");
        return ESP_OK;
    }

    // Create mutex for thread-safe access
    s_state_mutex = xSemaphoreCreateMutex();
    if (s_state_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create state mutex");
        return ESP_ERR_NO_MEM;
    }

    // Try to load saved state
    esp_err_t err = sf_state_load();

    if (err == ESP_ERR_NVS_NOT_FOUND || err == ESP_ERR_NOT_FOUND) {
        // No saved state, initialize defaults
        ESP_LOGI(TAG, "No saved state found, creating new game");
        init_default_state();
    } else if (err != ESP_OK) {
        // Load failed for other reason, but continue with defaults
        ESP_LOGW(TAG, "Failed to load state (0x%x), using defaults", err);
        init_default_state();
    } else {
        // Successfully loaded
        ESP_LOGI(TAG, "Loaded saved game state");
        ESP_LOGI(TAG, "  Tier: %d, Cycles: %" PRIu64 ", Ghosts: %" PRIu32 ", Exploits: %" PRIu16 ", Cred: %" PRIu16,
                 s_game_state.current_tier,
                 s_game_state.resources.cycles,
                 s_game_state.resources.ghosts,
                 s_game_state.resources.exploits,
                 s_game_state.resources.cred);
    }

    s_initialized = true;
    return ESP_OK;
}

esp_err_t sf_state_save(void) {
    if (!s_initialized) {
        ESP_LOGW(TAG, "Cannot save: state not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    lock_state();

    // Update save timestamp
    s_game_state.last_save_time = get_timestamp();

    // Open NVS
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS for writing: %s", esp_err_to_name(err));
        unlock_state();
        return err;
    }

    // Write state as blob
    err = nvs_set_blob(nvs_handle, NVS_KEY_STATE, &s_game_state, sizeof(sf_game_state_t));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to write state to NVS: %s", esp_err_to_name(err));
        nvs_close(nvs_handle);
        unlock_state();
        return err;
    }

    // Commit changes
    err = nvs_commit(nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit NVS: %s", esp_err_to_name(err));
    } else {
        ESP_LOGD(TAG, "Game state saved successfully");
    }

    nvs_close(nvs_handle);
    unlock_state();

    return err;
}

esp_err_t sf_state_load(void) {
    // Open NVS
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        if (err == ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGI(TAG, "NVS namespace not found (new installation)");
        } else {
            ESP_LOGE(TAG, "Failed to open NVS for reading: %s", esp_err_to_name(err));
        }
        return err;
    }

    lock_state();

    // Read state blob
    size_t required_size = sizeof(sf_game_state_t);
    err = nvs_get_blob(nvs_handle, NVS_KEY_STATE, &s_game_state, &required_size);

    if (err != ESP_OK) {
        if (err == ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGI(TAG, "No saved game state found");
        } else {
            ESP_LOGE(TAG, "Failed to read state from NVS: %s", esp_err_to_name(err));
        }
        unlock_state();
        nvs_close(nvs_handle);
        return err;
    }

    // Verify save version
    if (s_game_state.save_version != SAVE_VERSION) {
        ESP_LOGW(TAG, "Save version mismatch: expected %d, got %d",
                 SAVE_VERSION, s_game_state.save_version);
        // Could implement migration here if needed
        // For now, treat as invalid
        unlock_state();
        nvs_close(nvs_handle);
        return ESP_ERR_INVALID_VERSION;
    }

    // Validate loaded state
    if (s_game_state.current_tier >= 8) {
        ESP_LOGE(TAG, "Invalid tier in saved state: %d", s_game_state.current_tier);
        unlock_state();
        nvs_close(nvs_handle);
        return ESP_ERR_INVALID_STATE;
    }

    if (s_game_state.discovery_count > SF_MAX_DISCOVERIES) {
        ESP_LOGW(TAG, "Discovery count too high: %d, clamping to %d",
                 s_game_state.discovery_count, SF_MAX_DISCOVERIES);
        s_game_state.discovery_count = SF_MAX_DISCOVERIES;
    }

    unlock_state();
    nvs_close(nvs_handle);

    ESP_LOGI(TAG, "Loaded state: version=%d, tier=%d, discoveries=%d",
             s_game_state.save_version, s_game_state.current_tier, s_game_state.discovery_count);

    return ESP_OK;
}

esp_err_t sf_state_reset(void) {
    if (!s_initialized) {
        ESP_LOGW(TAG, "Cannot reset: state not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    lock_state();

    ESP_LOGI(TAG, "Resetting game state for prestige");

    // Store values to keep
    uint16_t keep_cred = s_game_state.resources.cred;
    uint32_t keep_total_scans = s_game_state.total_scans;
    uint32_t keep_total_devices = s_game_state.total_devices_seen;
    uint16_t keep_manufacturers = s_game_state.unique_manufacturers;
    uint16_t keep_service_uuids = s_game_state.unique_service_uuids;
    uint8_t keep_rarities = s_game_state.rarities_found;

    // Reset to defaults
    init_default_state();

    // Restore kept values
    s_game_state.resources.cred = keep_cred;
    s_game_state.total_scans = keep_total_scans;
    s_game_state.total_devices_seen = keep_total_devices;
    s_game_state.unique_manufacturers = keep_manufacturers;
    s_game_state.unique_service_uuids = keep_service_uuids;
    s_game_state.rarities_found = keep_rarities;

    unlock_state();

    ESP_LOGI(TAG, "State reset complete. Retained: %" PRIu16 " cred, %" PRIu32 " total scans",
             keep_cred, keep_total_scans);

    // Save reset state
    return sf_state_save();
}

// ============================================================================
// PUBLIC API: STATE ACCESS
// ============================================================================

const sf_game_state_t* sf_state_get(void) {
    if (!s_initialized) {
        ESP_LOGW(TAG, "State not initialized");
        return NULL;
    }

    // Return read-only pointer
    // Caller should lock if doing multiple operations
    return &s_game_state;
}

const sf_resources_t* sf_state_get_resources(void) {
    if (!s_initialized) {
        ESP_LOGW(TAG, "State not initialized");
        return NULL;
    }

    return &s_game_state.resources;
}

// ============================================================================
// PUBLIC API: RESOURCE MANAGEMENT
// ============================================================================

void sf_state_add_resources(const sf_resources_t *resources) {
    if (!s_initialized || resources == NULL) {
        ESP_LOGW(TAG, "Cannot add resources: invalid state or NULL pointer");
        return;
    }

    lock_state();

    // Add resources
    s_game_state.resources.cycles += resources->cycles;
    s_game_state.resources.ghosts += resources->ghosts;
    s_game_state.resources.exploits += resources->exploits;
    s_game_state.resources.cred += resources->cred;

    // Update lifetime cycles
    s_game_state.lifetime_cycles += resources->cycles;

    // Update last active time
    s_game_state.last_active_time = get_timestamp();

    ESP_LOGD(TAG, "Added resources: +%" PRIu64 " cycles, +%" PRIu32 " ghosts, +%" PRIu16 " exploits, +%" PRIu16 " cred",
             resources->cycles, resources->ghosts, resources->exploits, resources->cred);

    // Mark UI as dirty
    s_dirty = true;

    unlock_state();
}

bool sf_state_spend_resources(const sf_resources_t *cost) {
    if (!s_initialized || cost == NULL) {
        ESP_LOGW(TAG, "Cannot spend resources: invalid state or NULL pointer");
        return false;
    }

    lock_state();

    // Check if we can afford it
    bool can_afford = (s_game_state.resources.cycles >= cost->cycles &&
                      s_game_state.resources.ghosts >= cost->ghosts &&
                      s_game_state.resources.exploits >= cost->exploits &&
                      s_game_state.resources.cred >= cost->cred);

    if (!can_afford) {
        ESP_LOGD(TAG, "Cannot afford: need %" PRIu64 " cycles (have %" PRIu64 "), %" PRIu32 " ghosts (have %" PRIu32 "), %" PRIu16 " exploits (have %" PRIu16 "), %" PRIu16 " cred (have %" PRIu16 ")",
                 cost->cycles, s_game_state.resources.cycles,
                 cost->ghosts, s_game_state.resources.ghosts,
                 cost->exploits, s_game_state.resources.exploits,
                 cost->cred, s_game_state.resources.cred);
        unlock_state();
        return false;
    }

    // Deduct resources
    s_game_state.resources.cycles -= cost->cycles;
    s_game_state.resources.ghosts -= cost->ghosts;
    s_game_state.resources.exploits -= cost->exploits;
    s_game_state.resources.cred -= cost->cred;

    ESP_LOGD(TAG, "Spent resources: -%" PRIu64 " cycles, -%" PRIu32 " ghosts, -%" PRIu16 " exploits, -%" PRIu16 " cred",
             cost->cycles, cost->ghosts, cost->exploits, cost->cred);

    // Mark UI as dirty
    s_dirty = true;

    unlock_state();

    return true;
}

// ============================================================================
// PUBLIC API: MULTIPLIER CALCULATION
// ============================================================================

void sf_state_get_multipliers(sf_multipliers_t *out) {
    if (out == NULL) {
        ESP_LOGW(TAG, "NULL output pointer for multipliers");
        return;
    }

    // Initialize to base values (1.0 = no bonus)
    memset(out, 0, sizeof(sf_multipliers_t));
    out->range_mult = 1.0f;
    out->speed_mult = 1.0f;
    out->rare_find_mult = 1.0f;
    out->offline_mult = 1.0f;
    out->proximity_mult = 1.0f;
    out->diversity_mult = 1.0f;
    out->streak_mult = 1.0f;
    out->cred_mult = 1.0f;

    if (!s_initialized) {
        return;
    }

    lock_state();

    // Calculate multipliers from upgrades
    // Iterate through all unlocked tiers
    for (uint8_t tier = 0; tier < 8; tier++) {
        if (!s_game_state.tier_unlocked[tier]) {
            continue;
        }

        // Check all upgrades in this tier
        for (uint8_t category = 0; category < UPGRADE_CAT_COUNT; category++) {
            for (uint8_t slot = 0; slot < 3; slot++) {
                uint8_t index = (tier * 12) + (category * 3) + slot;
                uint8_t level = s_game_state.upgrade_levels[index];

                if (level == 0) {
                    continue;
                }

                // Get upgrade definition to determine its effect
                const sf_tier_def_t *tier_def = sf_tier_get_def(tier);
                if (tier_def == NULL) {
                    continue;
                }

                // Find the upgrade in the tier definition
                const sf_upgrade_def_t *upgrade = NULL;
                for (uint8_t i = 0; i < tier_def->upgrade_count; i++) {
                    if (tier_def->upgrades[i].category == category &&
                        tier_def->upgrades[i].slot == slot) {
                        upgrade = &tier_def->upgrades[i];
                        break;
                    }
                }

                if (upgrade == NULL) {
                    continue;
                }

                // Calculate effect (additive bonus)
                float effect = sf_upgrade_get_effect(upgrade, level);

                // Apply to appropriate multiplier based on category
                switch (category) {
                    case UPGRADE_CAT_ANTENNA:
                        // Antenna upgrades affect range/signal strength
                        out->range_mult += effect;
                        break;

                    case UPGRADE_CAT_PROCESSING:
                        // Processing upgrades affect scan speed
                        out->speed_mult += effect;
                        break;

                    case UPGRADE_CAT_STORAGE:
                        // Storage doesn't multiply, but affects capacity
                        // Not tracked in multipliers (handled separately)
                        break;

                    case UPGRADE_CAT_PASSIVE:
                        // Passive upgrades affect rare finds and offline earnings
                        out->rare_find_mult += effect;
                        out->offline_mult += effect;
                        break;

                    default:
                        break;
                }
            }
        }
    }

    // Calculate diversity multiplier (bonus from unique discoveries)
    // +1% per 10 unique devices, capped at +50%
    uint16_t discovery_bonus = s_game_state.discovery_count / 10;
    if (discovery_bonus > 50) {
        discovery_bonus = 50;
    }
    out->diversity_mult += (discovery_bonus / 100.0f);

    // Calculate streak multiplier (+5% per streak level, max 10 levels)
    uint8_t streak_bonus = s_game_state.current_streak;
    if (streak_bonus > 10) {
        streak_bonus = 10;
    }
    out->streak_mult += (streak_bonus * 0.05f);

    // Calculate cred multiplier (prestige bonus)
    // +2% per cred, representing permanent upgrades
    if (s_game_state.resources.cred > 0) {
        out->cred_mult += (s_game_state.resources.cred * 0.02f);
    }

    unlock_state();

    ESP_LOGD(TAG, "Multipliers: range=%.2f, speed=%.2f, rare=%.2f, offline=%.2f, diversity=%.2f, streak=%.2f, cred=%.2f",
             out->range_mult, out->speed_mult, out->rare_find_mult, out->offline_mult,
             out->diversity_mult, out->streak_mult, out->cred_mult);
}

// ============================================================================
// ADDITIONAL HELPER FUNCTIONS
// ============================================================================

// Increment upgrade level (called by upgrade system)
esp_err_t sf_state_increment_upgrade(uint8_t tier, sf_upgrade_category_t category, uint8_t slot) {
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (tier >= 8 || category >= UPGRADE_CAT_COUNT || slot >= 3) {
        ESP_LOGE(TAG, "Invalid upgrade indices: tier=%d, cat=%d, slot=%d", tier, category, slot);
        return ESP_ERR_INVALID_ARG;
    }

    lock_state();

    uint8_t index = (tier * 12) + (category * 3) + slot;

    if (index >= 96) {
        ESP_LOGE(TAG, "Upgrade index out of bounds: %d", index);
        unlock_state();
        return ESP_ERR_INVALID_ARG;
    }

    s_game_state.upgrade_levels[index]++;

    ESP_LOGD(TAG, "Incremented upgrade[%d] to level %d", index, s_game_state.upgrade_levels[index]);

    unlock_state();

    return ESP_OK;
}

// Update statistics
void sf_state_increment_stat(uint32_t *stat_field) {
    if (!s_initialized || stat_field == NULL) {
        return;
    }

    lock_state();
    (*stat_field)++;
    unlock_state();
}

// Get time since last save (for auto-save logic)
uint32_t sf_state_get_time_since_save(void) {
    if (!s_initialized) {
        return 0;
    }

    lock_state();
    uint32_t current_time = get_timestamp();
    uint32_t elapsed = current_time - s_game_state.last_save_time;
    unlock_state();

    return elapsed;
}

// Check if auto-save is needed
bool sf_state_should_autosave(uint32_t interval_seconds) {
    return sf_state_get_time_since_save() >= interval_seconds;
}

// Unlock a tier (called by tier system)
esp_err_t sf_state_unlock_tier(uint8_t tier_id) {
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (tier_id >= 8) {
        ESP_LOGE(TAG, "Invalid tier ID: %d", tier_id);
        return ESP_ERR_INVALID_ARG;
    }

    lock_state();

    s_game_state.tier_unlocked[tier_id] = true;
    ESP_LOGI(TAG, "Unlocked tier %d", tier_id);

    unlock_state();

    return ESP_OK;
}

// Set current tier (called by tier system)
esp_err_t sf_state_set_current_tier(uint8_t tier_id) {
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (tier_id >= 8) {
        ESP_LOGE(TAG, "Invalid tier ID: %d", tier_id);
        return ESP_ERR_INVALID_ARG;
    }

    lock_state();

    if (!s_game_state.tier_unlocked[tier_id]) {
        ESP_LOGW(TAG, "Cannot set tier %d: not unlocked", tier_id);
        unlock_state();
        return ESP_ERR_INVALID_STATE;
    }

    s_game_state.current_tier = tier_id;
    ESP_LOGI(TAG, "Changed to tier %d", tier_id);

    unlock_state();

    return ESP_OK;
}

// Add a discovery
esp_err_t sf_state_add_discovery(const uint8_t hash[8], sf_rarity_t rarity) {
    if (!s_initialized || hash == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    lock_state();

    // Check if already discovered
    for (uint16_t i = 0; i < s_game_state.discovery_count; i++) {
        if (memcmp(s_game_state.discoveries[i].hash, hash, 8) == 0) {
            // Already discovered, increment sightings
            s_game_state.discoveries[i].sightings++;
            unlock_state();
            return ESP_OK;  // Not a new discovery
        }
    }

    // New discovery
    if (s_game_state.discovery_count >= SF_MAX_DISCOVERIES) {
        ESP_LOGW(TAG, "Discovery list full, cannot add new entry");
        unlock_state();
        return ESP_ERR_NO_MEM;
    }

    // Add new discovery
    sf_discovery_t *new_discovery = &s_game_state.discoveries[s_game_state.discovery_count];
    memcpy(new_discovery->hash, hash, 8);
    new_discovery->first_seen = get_timestamp();
    new_discovery->sightings = 1;
    new_discovery->rarity = rarity;

    s_game_state.discovery_count++;

    // Update rarity bitmask
    s_game_state.rarities_found |= (1 << rarity);

    // Update streak
    uint32_t current_time = get_timestamp();
    uint32_t time_since_last = current_time - s_game_state.last_discovery_time;

    if (time_since_last < 300) {  // Within 5 minutes = streak continues
        s_game_state.current_streak++;
    } else {
        s_game_state.current_streak = 1;  // Reset streak
    }

    s_game_state.last_discovery_time = current_time;

    ESP_LOGI(TAG, "New discovery #%d (rarity=%d, streak=%d)",
             s_game_state.discovery_count, rarity, s_game_state.current_streak);

    unlock_state();

    return ESP_ERR_NOT_FOUND;  // Signal new discovery
}

// ============================================================================
// DIRTY FLAG SYSTEM
// ============================================================================

void sf_state_set_dirty(void) {
    s_dirty = true;
}

bool sf_state_is_dirty(void) {
    return s_dirty;
}

void sf_state_clear_dirty(void) {
    s_dirty = false;
}
