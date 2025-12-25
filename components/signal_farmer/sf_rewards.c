#include "sf_rewards.h"
#include "fingerprint.h"
#include "sf_state.h"
#include "esp_log.h"
#include <string.h>
#include <inttypes.h>

static const char *TAG = "sf_rewards";

// Tracking for cycles per second calculation
static uint32_t s_recent_cycles = 0;
static uint32_t s_last_calc_time = 0;

/**
 * Get RSSI proximity multiplier
 */
static float get_rssi_multiplier(int8_t rssi) {
    if (rssi >= -40) return 3.0f;
    if (rssi >= -50) return 2.5f;
    if (rssi >= -60) return 2.0f;
    if (rssi >= -70) return 1.5f;
    if (rssi >= -80) return 1.0f;
    return 0.5f;  // < -90 dBm
}

/**
 * Check if device has a custom (non-standard) service UUID
 */
static bool has_custom_service_uuid(const fingerprint_features_t *features) {
    // Standard Bluetooth SIG UUIDs are in the range 0x1800-0x18FF and 0xFE00-0xFFFF
    for (int i = 0; i < features->service_uuids_16_count; i++) {
        uint16_t uuid = features->service_uuids_16[i];
        if ((uuid < 0x1800 || uuid > 0x18FF) && (uuid < 0xFE00 || uuid > 0xFFFF)) {
            return true;
        }
    }
    // Any 128-bit UUID is considered custom
    if (features->service_uuids_128_count > 0) {
        return true;
    }
    return false;
}

/**
 * Check if device is a medical device based on service UUIDs or appearance
 */
static bool is_medical_device(const fingerprint_features_t *features) {
    // Medical service UUIDs
    for (int i = 0; i < features->service_uuids_16_count; i++) {
        uint16_t uuid = features->service_uuids_16[i];
        // Glucose, Blood Pressure, Pulse Oximeter, Weight Scale, Insulin Pump, etc.
        if (uuid == 0x1808 || uuid == 0x1810 || uuid == 0x1822 ||
            uuid == 0x181D || uuid == 0x1823 || uuid == 0x183A) {
            return true;
        }
    }
    // Medical appearance values
    if (features->appearance) {
        uint16_t category = features->appearance & 0xFFC0;
        // Glucose Meter, Blood Pressure, Pulse Oximeter, Weight Scale, Insulin Pump
        if (category == 0x0440 || category == 0x0380 || category == 0x0540 ||
            category == 0x0580 || category == 0x0640 || category == 0x0680) {
            return true;
        }
    }
    return false;
}

/**
 * Check if device is a smart home device
 */
static bool is_smart_home_device(const fingerprint_features_t *features) {
    // Check device name for known smart home brands
    if (features->device_name[0]) {
        const char *name = features->device_name;
        if (strstr(name, "FELLOW") || strstr(name, "Fellow") ||
            strstr(name, "Hue") || strstr(name, "LIFX") ||
            strstr(name, "Nest") || strstr(name, "Ring") ||
            strstr(name, "Ecobee") || strstr(name, "SmartThings")) {
            return true;
        }
    }
    return false;
}

/**
 * Check if device is an Aranet4 sensor
 */
static bool is_aranet4(const fingerprint_features_t *features) {
    if (features->device_name[0]) {
        return (strstr(features->device_name, "Aranet4") != NULL);
    }
    return false;
}

/**
 * Get Apple device type from manufacturer data
 */
static uint8_t get_apple_type(const fingerprint_features_t *features) {
    if (features->manufacturer_id == 0x004C && features->manufacturer_data_len >= 1) {
        return features->manufacturer_data[0];
    }
    return 0xFF;
}

// Determine rarity from device features
sf_rarity_t sf_get_rarity(const fingerprint_features_t *features) {
    if (!features) {
        return RARITY_COMMON;
    }

    // LEGENDARY check - should be handled externally as it requires state check
    // (first discovery of any Epic type)

    // EPIC checks (200+ cycles + Ghosts + Exploits)
    // SHIELD (custom manufacturer 0x3456)
    if (features->manufacturer_id == 0x3456) {
        ESP_LOGI(TAG, "EPIC: SHIELD device detected");
        return RARITY_EPIC;
    }

    // Medical devices
    if (is_medical_device(features)) {
        ESP_LOGI(TAG, "EPIC: Medical device detected");
        return RARITY_EPIC;
    }

    // Aranet4 sensor
    if (is_aranet4(features)) {
        ESP_LOGI(TAG, "EPIC: Aranet4 sensor detected");
        return RARITY_EPIC;
    }

    // RARE checks (50-100 cycles + Ghosts)
    // Smart home devices
    if (is_smart_home_device(features)) {
        ESP_LOGI(TAG, "RARE: Smart home device detected");
        return RARITY_RARE;
    }

    // Custom service UUID
    if (has_custom_service_uuid(features)) {
        ESP_LOGI(TAG, "RARE: Custom service UUID detected");
        return RARITY_RARE;
    }

    // AirTag/FindMy (Apple type 0x12)
    uint8_t apple_type = get_apple_type(features);
    if (apple_type == 0x12) {
        ESP_LOGI(TAG, "RARE: AirTag/FindMy detected");
        return RARITY_RARE;
    }

    // UNCOMMON checks (10-25 cycles + chance for Ghost)
    // AirPods (Apple type 0x07)
    if (apple_type == 0x07) {
        ESP_LOGI(TAG, "UNCOMMON: AirPods detected");
        return RARITY_UNCOMMON;
    }

    // Named device (has non-empty name)
    if (features->device_name[0] != '\0') {
        ESP_LOGI(TAG, "UNCOMMON: Named device detected: %s", features->device_name);
        return RARITY_UNCOMMON;
    }

    // Heart Rate Monitor (service UUID 0x180D)
    for (int i = 0; i < features->service_uuids_16_count; i++) {
        if (features->service_uuids_16[i] == 0x180D) {
            ESP_LOGI(TAG, "UNCOMMON: Heart Rate Monitor detected");
            return RARITY_UNCOMMON;
        }
    }

    // COMMON checks (1-5 cycles)
    // Apple Nearby (type 0x10)
    if (apple_type == 0x10) {
        return RARITY_COMMON;
    }

    // Samsung phones (manufacturer 0x0075)
    if (features->manufacturer_id == 0x0075) {
        return RARITY_COMMON;
    }

    // Generic unknown
    return RARITY_COMMON;
}

/**
 * Get base reward values for a given rarity
 */
static void get_base_reward(sf_rarity_t rarity, uint8_t apple_type,
                           uint32_t *cycles, uint16_t *ghosts, uint8_t *exploits) {
    switch (rarity) {
        case RARITY_EPIC:
            // SHIELD device
            if (apple_type == 0xFF) {  // Not Apple, check if SHIELD
                // Note: We can't easily determine if it's SHIELD vs Medical vs Aranet4 here
                // Default to SHIELD values, caller should handle specifics
                *cycles = 200;
                *ghosts = 5;
                *exploits = 1;
            } else {
                // Default Epic
                *cycles = 250;
                *ghosts = 8;
                *exploits = 0;
            }
            break;

        case RARITY_RARE:
            // Custom UUID gets more
            *cycles = 75;
            *ghosts = 3;
            *exploits = 0;
            // Note: Specific types like Smart Home (50+2) or AirTag (60+2)
            // will be adjusted by caller if needed
            break;

        case RARITY_UNCOMMON:
            // AirPods get 15, Named get 20, Heart Rate gets 25
            if (apple_type == 0x07) {
                *cycles = 15;
                *ghosts = 0;
            } else {
                // Default to named device value
                *cycles = 20;
                *ghosts = 0;
            }
            *exploits = 0;
            break;

        case RARITY_COMMON:
        default:
            // Apple Nearby = 2, Samsung = 3, Generic = 1
            if (apple_type == 0x10) {
                *cycles = 2;
            } else {
                *cycles = 3;  // Default to Samsung, will be adjusted if needed
            }
            *ghosts = 0;
            *exploits = 0;
            break;
    }
}

/**
 * Fine-tune reward based on specific device characteristics
 */
static void adjust_reward_for_device(const fingerprint_features_t *features,
                                     sf_rarity_t rarity,
                                     uint32_t *cycles, uint16_t *ghosts, uint8_t *exploits) {
    uint8_t apple_type = get_apple_type(features);

    switch (rarity) {
        case RARITY_EPIC:
            // SHIELD (0x3456)
            if (features->manufacturer_id == 0x3456) {
                *cycles = 200;
                *ghosts = 5;
                *exploits = 1;
            }
            // Medical devices
            else if (is_medical_device(features)) {
                *cycles = 300;
                *ghosts = 10;
                *exploits = 0;
            }
            // Aranet4
            else if (is_aranet4(features)) {
                *cycles = 250;
                *ghosts = 8;
                *exploits = 0;
            }
            break;

        case RARITY_RARE:
            // Smart home devices
            if (is_smart_home_device(features)) {
                *cycles = 50;
                *ghosts = 2;
            }
            // AirTag/FindMy
            else if (apple_type == 0x12) {
                *cycles = 60;
                *ghosts = 2;
            }
            // Custom UUID (already set to 75+3 by base)
            break;

        case RARITY_UNCOMMON:
            // Heart Rate Monitor gets 25 + 1 ghost
            for (int i = 0; i < features->service_uuids_16_count; i++) {
                if (features->service_uuids_16[i] == 0x180D) {
                    *cycles = 25;
                    *ghosts = 1;
                    break;
                }
            }
            break;

        case RARITY_COMMON:
            // Generic unknown gets only 1
            if (features->manufacturer_id == 0 && apple_type == 0xFF) {
                *cycles = 1;
            }
            // Samsung stays at 3
            else if (features->manufacturer_id == 0x0075) {
                *cycles = 3;
            }
            // Apple Nearby stays at 2
            break;

        default:
            break;
    }
}

// Calculate reward for a scanned device
sf_reward_t sf_calculate_reward(const device_fingerprint_t *fp, int8_t rssi) {
    sf_reward_t reward = {0};

    if (!fp) {
        ESP_LOGW(TAG, "NULL fingerprint provided");
        return reward;
    }

    // Get device features
    const fingerprint_features_t *features = &fp->features;

    // Determine rarity
    reward.rarity = sf_get_rarity(features);

    // Get base reward values
    uint8_t apple_type = get_apple_type(features);
    get_base_reward(reward.rarity, apple_type,
                   &reward.cycles, &reward.ghosts, &reward.exploits);

    // Adjust for specific device characteristics
    adjust_reward_for_device(features, reward.rarity,
                            &reward.cycles, &reward.ghosts, &reward.exploits);

    // Apply RSSI proximity multiplier
    reward.proximity_mult = get_rssi_multiplier(rssi);

    // Apply multiplier to cycles (primary currency)
    reward.cycles = (uint32_t)(reward.cycles * reward.proximity_mult);

    // Get game state multipliers and apply them
    sf_multipliers_t multipliers = {0};
    sf_state_get_multipliers(&multipliers);

    // Apply game state multipliers
    float total_mult = 1.0f;
    total_mult *= (1.0f + multipliers.rare_find_mult);
    total_mult *= (1.0f + multipliers.diversity_mult);
    total_mult *= (1.0f + multipliers.streak_mult);
    total_mult *= (1.0f + multipliers.cred_mult);

    reward.cycles = (uint32_t)(reward.cycles * total_mult);
    reward.ghosts = (uint16_t)(reward.ghosts * total_mult);

    ESP_LOGI(TAG, "Reward calculated: %" PRIu32 " cycles, %u ghosts, %u exploits (rarity=%d, rssi=%d, mult=%.2f)",
             reward.cycles, reward.ghosts, reward.exploits,
             reward.rarity, rssi, reward.proximity_mult);

    return reward;
}

// Apply reward to game state
void sf_apply_reward(const sf_reward_t *reward) {
    if (!reward) {
        ESP_LOGW(TAG, "NULL reward provided");
        return;
    }

    // Create resources structure
    sf_resources_t resources = {
        .cycles = reward->cycles,
        .ghosts = reward->ghosts,
        .exploits = reward->exploits,
        .cred = 0  // Cred is only earned through prestige
    };

    // Add resources to game state
    sf_state_add_resources(&resources);

    // Track for cycles/sec calculation
    s_recent_cycles += reward->cycles;

    ESP_LOGI(TAG, "Applied reward: +%" PRIu32 " cycles, +%u ghosts, +%u exploits",
             reward->cycles, reward->ghosts, reward->exploits);
}

// Rolling window CPS tracking (30 second window)
#define CPS_WINDOW_MS 30000
#define CPS_BUCKETS 30  // 1 second per bucket
static uint32_t s_cycle_buckets[CPS_BUCKETS] = {0};
static uint8_t s_current_bucket = 0;
static uint32_t s_bucket_start_time = 0;

// Get cycles per second rate (for display) - 30 second rolling average
float sf_get_cycles_per_second(void) {
    uint32_t now = esp_log_timestamp();

    // Initialize on first call
    if (s_bucket_start_time == 0) {
        s_bucket_start_time = now;
        return 0.0f;
    }

    // Check if we need to advance to next bucket (every 1 second)
    uint32_t elapsed_ms = now - s_bucket_start_time;
    while (elapsed_ms >= 1000) {
        // Move to next bucket
        s_current_bucket = (s_current_bucket + 1) % CPS_BUCKETS;
        s_cycle_buckets[s_current_bucket] = 0;  // Clear the new bucket
        s_bucket_start_time += 1000;
        elapsed_ms = now - s_bucket_start_time;
    }

    // Add recent cycles to current bucket
    s_cycle_buckets[s_current_bucket] += s_recent_cycles;
    s_recent_cycles = 0;

    // Sum all buckets for total over window
    uint32_t total_cycles = 0;
    for (int i = 0; i < CPS_BUCKETS; i++) {
        total_cycles += s_cycle_buckets[i];
    }

    // Return average rate over the window
    return (float)total_cycles / (float)CPS_BUCKETS;
}
