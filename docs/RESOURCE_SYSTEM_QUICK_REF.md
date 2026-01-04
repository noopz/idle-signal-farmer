# Resource/Rarity System - Quick Reference

**TL;DR**: Copy-paste ready reference for implementing the reward system

---

## Rarity Score → Star Rating

```c
uint8_t score_to_rarity(int rarity_score) {
    if (rarity_score >= 80) return 5;  // ★★★★★ Legendary
    if (rarity_score >= 60) return 4;  // ★★★★☆ Epic
    if (rarity_score >= 40) return 3;  // ★★★☆☆ Rare
    if (rarity_score >= 20) return 2;  // ★★☆☆☆ Uncommon
    return 1;                          // ★☆☆☆☆ Common
}
```

---

## Manufacturer Scoring

```c
int score_manufacturer(uint16_t mfr_id) {
    // Common (0 points)
    if (mfr_id == 0x004C || mfr_id == 0x0075 || mfr_id == 0x00E0) return 0;

    // Uncommon (10 points)
    if (mfr_id == 0x0006 || mfr_id == 0x001D || mfr_id == 0x0002 ||
        mfr_id == 0x0046 || mfr_id == 0x00D2) return 10;

    // Rare (20-30 points)
    if (mfr_id == 0x0310 || mfr_id == 0x0087 || mfr_id == 0x038F) return 20;

    // Epic (40+ points)
    if (mfr_id == 0x0499 || mfr_id == 0x0059) return 40;

    // Legendary (60+ points)
    if (mfr_id == 0xFFFF) return 80;  // Invalid/privacy
    if (mfr_id == 0x0000) return 60;  // Unknown (requires sub-analysis)

    // Default: assume uncommon
    return 15;
}
```

---

## Service UUID Scoring

```c
int score_service_uuids(const fingerprint_features_t *feat) {
    int score = 0;

    for (int i = 0; i < feat->service_uuids_16_count; i++) {
        uint16_t uuid = feat->service_uuids_16[i];

        // Standard common (0 points)
        if (uuid == 0x1800 || uuid == 0x1801 || uuid == 0x180F) {
            score += 0;
        }
        // Standard uncommon (10 points)
        else if (uuid == 0x180A || uuid == 0x180D || uuid == 0x1812) {
            score += 10;
        }
        // Standard rare (15-20 points)
        else if (uuid == 0x1820 || uuid == 0x1808 || uuid == 0x1822) {
            score += 15;
        }
        // Proprietary common (10 points)
        else if (uuid == 0xFE9F || uuid == 0xFEAA || uuid == 0xFE2C) {
            score += 10;
        }
        // Proprietary rare (30-40 points)
        else if (uuid >= 0xFC00 && uuid <= 0xFDFF) {
            score += 40;  // Vendor reserved range
        }
        else if (uuid >= 0xFE00 && uuid <= 0xFEFF) {
            score += 30;  // Member reserved range
        }
        // Custom/undocumented (50+ points)
        else if (uuid < 0x1800) {
            score += 50;  // Completely custom
        }
        else {
            score += 5;  // Unknown standard UUID
        }
    }

    return score;
}
```

---

## RSSI Multipliers

```c
float get_rssi_multiplier(int8_t rssi) {
    if (rssi >= -40) return 3.0f;   // Touching
    if (rssi >= -50) return 2.5f;   // Very Close
    if (rssi >= -60) return 2.0f;   // Close
    if (rssi >= -70) return 1.5f;   // Medium
    if (rssi >= -80) return 1.2f;   // Far
    if (rssi >= -90) return 1.0f;   // Distant
    return 0.8f;                     // Very Distant
}
```

---

## First Catch Rewards (Base)

```c
typedef struct {
    uint16_t signal;
    uint16_t data_fragments;
    uint16_t essence;
} base_reward_t;

const base_reward_t FIRST_CATCH_REWARDS[5] = {
    {10, 5, 0},      // ★☆☆☆☆ Common
    {25, 10, 0},     // ★★☆☆☆ Uncommon
    {50, 20, 1},     // ★★★☆☆ Rare
    {100, 40, 3},    // ★★★★☆ Epic
    {200, 80, 10}    // ★★★★★ Legendary
};
```

---

## Re-Sighting Rewards

```c
int calculate_resighting_signal(int8_t rssi, uint8_t rarity) {
    int signal = 1;  // Base

    // Proximity bonus
    if (rssi >= -50) signal += 5;
    else if (rssi >= -60) signal += 3;
    else if (rssi >= -70) signal += 1;

    // Rarity bonus
    if (rarity >= 4) signal += 5;
    else if (rarity >= 3) signal += 2;

    return signal;
}
```

---

## Artifact Triggers (Copy-Paste)

```c
typedef struct {
    const char *name;
    bool (*check)(const device_fingerprint_t *fp);
    float multiplier;
} artifact_def_t;

// SHIELD Prototype
bool is_shield_device(const device_fingerprint_t *fp) {
    return (fp->features.service_uuids_16_count > 0 &&
            fp->features.service_uuids_16[0] == 0x3456 &&
            strcmp(fp->features.device_name, "SHIELD") == 0);
}

// Medical Monitor
bool is_medical_device(const device_fingerprint_t *fp) {
    for (int i = 0; i < fp->features.service_uuids_16_count; i++) {
        uint16_t uuid = fp->features.service_uuids_16[i];
        if (uuid == 0x1808 || // Glucose
            uuid == 0x180D || // Heart Rate
            uuid == 0x1822 || // Pulse Oximeter
            uuid == 0x1810) { // Blood Pressure
            return true;
        }
    }
    return false;
}

// IPv6 Pioneer
bool is_ipv6_device(const device_fingerprint_t *fp) {
    for (int i = 0; i < fp->features.service_uuids_16_count; i++) {
        if (fp->features.service_uuids_16[i] == 0x1820) {
            return true;
        }
    }
    return false;
}

// Privacy Phantom
bool is_privacy_device(const device_fingerprint_t *fp) {
    return (fp->features.manufacturer_id == 0xFFFF);
}

// Unknown Entity
bool is_unknown_with_custom_uuid(const device_fingerprint_t *fp) {
    if (fp->features.manufacturer_id != 0x0000) return false;

    for (int i = 0; i < fp->features.service_uuids_16_count; i++) {
        uint16_t uuid = fp->features.service_uuids_16[i];
        if (uuid < 0x1800 || (uuid >= 0xFC00 && uuid <= 0xFEFF)) {
            return true;  // Custom or proprietary UUID
        }
    }
    return false;
}

const artifact_def_t ARTIFACTS[] = {
    {"SHIELD Prototype", is_shield_device, 1.05f},
    {"Medical Monitor", is_medical_device, 1.15f},
    {"IPv6 Pioneer", is_ipv6_device, 1.08f},
    {"Privacy Phantom", is_privacy_device, 1.05f},
    {"Unknown Entity", is_unknown_with_custom_uuid, 1.10f},
    {NULL, NULL, 1.0f}
};
```

---

## Discovery Streak Bonuses

```c
typedef enum {
    STREAK_NONE = 0,
    STREAK_DISCOVERY = 3,      // 3 in 5 min → +50% Signal
    STREAK_HOT = 5,            // 5 in 10 min → +100% Signal, +50% Fragments
    STREAK_FRENZY = 10         // 10 in 15 min → +200% All
} streak_tier_t;

float get_streak_multiplier(streak_tier_t tier) {
    switch (tier) {
        case STREAK_FRENZY: return 3.0f;
        case STREAK_HOT: return 2.0f;
        case STREAK_DISCOVERY: return 1.5f;
        default: return 1.0f;
    }
}
```

---

## Diversity Multiplier

```c
float calculate_diversity_multiplier(diversity_stats_t *stats) {
    float mult = 1.0f;

    // Manufacturer bonus: +5% per 5 manufacturers
    mult += (stats->manufacturer_count / 5) * 0.05f;

    // Service bonus: +3% per 10 services
    mult += (stats->service_uuid_count / 10) * 0.03f;

    // Device type bonus: +2% per type
    mult += (stats->device_type_count * 0.02f);

    // Complete rarity set bonus
    if (stats->has_all_rarities) {
        mult += 0.10f;
    }

    return mult;
}
```

---

## Complete Reward Calculation (All Multipliers)

```c
typedef struct {
    uint16_t signal;
    uint16_t data_fragments;
    uint16_t essence;
    bool is_artifact;
    char artifact_name[32];
} scan_reward_t;

scan_reward_t calculate_complete_reward(
    const device_fingerprint_t *fp,
    int8_t rssi,
    bool is_first_catch,
    diversity_stats_t *div_stats,
    streak_tier_t streak,
    float artifact_mult
) {
    scan_reward_t reward = {0};

    // Base rewards
    uint8_t rarity = fp->confidence;  // Assuming stored as 1-5
    const base_reward_t *base = &FIRST_CATCH_REWARDS[rarity - 1];

    if (is_first_catch) {
        reward.signal = base->signal;
        reward.data_fragments = base->data_fragments;
        reward.essence = base->essence;

        // Apply RSSI multiplier
        float rssi_mult = get_rssi_multiplier(rssi);
        reward.signal = (uint16_t)(reward.signal * rssi_mult);
        reward.data_fragments = (uint16_t)(reward.data_fragments * rssi_mult);

        // Apply diversity multiplier
        float div_mult = calculate_diversity_multiplier(div_stats);
        reward.signal = (uint16_t)(reward.signal * div_mult);
        reward.data_fragments = (uint16_t)(reward.data_fragments * div_mult);
        reward.essence = (uint16_t)(reward.essence * div_mult);

        // Apply streak multiplier
        float streak_mult = get_streak_multiplier(streak);
        reward.signal = (uint16_t)(reward.signal * streak_mult);
        reward.data_fragments = (uint16_t)(reward.data_fragments * streak_mult);
        reward.essence = (uint16_t)(reward.essence * streak_mult);

        // Apply artifact multiplier
        reward.signal = (uint16_t)(reward.signal * artifact_mult);
        reward.data_fragments = (uint16_t)(reward.data_fragments * artifact_mult);
        reward.essence = (uint16_t)(reward.essence * artifact_mult);

        // Check for artifact unlock
        for (int i = 0; ARTIFACTS[i].name != NULL; i++) {
            if (ARTIFACTS[i].check(fp)) {
                reward.is_artifact = true;
                strncpy(reward.artifact_name, ARTIFACTS[i].name, 31);
                break;
            }
        }

        // Bonus rewards for special conditions
        if (rarity >= 4) {
            reward.data_fragments += 50;  // Epic/Legendary bonus
        }
        if (fp->features.manufacturer_id == 0xFFFF) {
            reward.essence += 5;  // Privacy device bonus
        }
        if (score_service_uuids(&fp->features) >= 50) {
            reward.data_fragments += 50;  // Custom UUID bonus
        }
    } else {
        // Re-sighting
        reward.signal = calculate_resighting_signal(rssi, rarity);
        reward.signal = (uint16_t)(reward.signal * artifact_mult);
    }

    return reward;
}
```

---

## Special Bonuses Lookup Table

```c
typedef struct {
    const char *condition;
    uint16_t signal;
    uint16_t fragments;
    uint16_t essence;
} special_bonus_t;

const special_bonus_t SPECIAL_BONUSES[] = {
    // Manufacturer milestones
    {"First rare manufacturer", 50, 20, 2},
    {"First epic manufacturer", 100, 50, 5},
    {"First legendary manufacturer", 200, 100, 10},
    {"Complete Big 3 (Apple/Samsung/Google)", 100, 30, 0},
    {"Complete audio set (Bose/Sony/Beats)", 150, 40, 3},
    {"Complete fitness set (Fitbit/Garmin/Polar)", 200, 60, 5},

    // Discovery achievements
    {"First medical device", 300, 100, 10},
    {"First SHIELD device", 100, 50, 10},
    {"First custom UUID", 50, 50, 0},
    {"5 proprietary UUIDs", 100, 100, 5},
    {"10 proprietary UUIDs", 200, 200, 10},

    // Proximity achievements
    {"First touching range (<-40 dBm)", 50, 10, 0},
    {"10 very close scans (>-50 dBm)", 100, 25, 2},

    // Collection milestones
    {"25 unique devices", 0, 0, 5},
    {"50 unique devices", 0, 0, 5},
    {"100 unique devices", 0, 0, 10},

    {NULL, 0, 0, 0}
};
```

---

## Example Use in Code

```c
// In fingerprint_process_scan()
bool fingerprint_process_scan(const ble_scan_result_t *scan) {
    // ... fingerprint calculation ...

    bool is_new = !creature_storage_exists(fp.hash);

    // Get current bonuses
    diversity_stats_t div_stats;
    rewards_get_diversity_stats(&div_stats);

    streak_tier_t streak = rewards_get_current_streak();

    float artifact_mult = rewards_get_artifact_multiplier();

    // Calculate reward
    scan_reward_t reward = calculate_complete_reward(
        &fp,
        scan->rssi,
        is_new,
        &div_stats,
        streak,
        artifact_mult
    );

    // Award currencies
    player_add_signal(reward.signal);
    player_add_data_fragments(reward.data_fragments);
    player_add_essence(reward.essence);

    // Show UI
    ui_show_reward(&reward);

    if (is_new) {
        creature_storage_add(&fp);

        if (reward.is_artifact) {
            artifacts_unlock(reward.artifact_name);
            ui_show_artifact_unlock(reward.artifact_name);
        }
    }

    return is_new;
}
```

---

## UI Display Strings

```c
const char* get_rarity_string(uint8_t rarity) {
    switch (rarity) {
        case 5: return "★★★★★ LEGENDARY";
        case 4: return "★★★★☆ EPIC";
        case 3: return "★★★☆☆ RARE";
        case 2: return "★★☆☆☆ UNCOMMON";
        case 1: return "★☆☆☆☆ COMMON";
        default: return "☆☆☆☆☆ UNKNOWN";
    }
}

const char* get_rarity_color(uint8_t rarity) {
    switch (rarity) {
        case 5: return "#FF6B35";  // Orange-red (legendary)
        case 4: return "#9D4EDD";  // Purple (epic)
        case 3: return "#4361EE";  // Blue (rare)
        case 2: return "#06D6A0";  // Green (uncommon)
        case 1: return "#8D99AE";  // Gray (common)
        default: return "#FFFFFF";
    }
}
```

---

## Data Structures

```c
// Player currency balance
typedef struct {
    uint32_t signal;
    uint32_t data_fragments;
    uint32_t essence;
    uint32_t artifacts_unlocked;  // Bitfield
} player_wallet_t;

// Diversity tracking
typedef struct {
    uint16_t manufacturer_ids[64];
    uint8_t manufacturer_count;
    uint16_t service_uuids[128];
    uint8_t service_uuid_count;
    uint8_t device_type_bitfield;  // Phone, Watch, Mouse, etc.
    uint8_t device_type_count;
    bool has_rarity[5];  // Has 1-star, 2-star, etc.
} diversity_stats_t;

// Discovery streak
typedef struct {
    int64_t timestamps[10];
    uint8_t count;
    streak_tier_t current_tier;
} discovery_streak_t;
```

---

## Expected Balancing Numbers

**15-minute mall walk**:
- New devices: 15-30
- Total Signal: 500-1200
- Total Fragments: 80-200
- Total Essence: 3-8
- Artifacts: 1-3

**1-hour session**:
- New devices: 50-100
- Total Signal: 2000-5000
- Total Fragments: 400-1000
- Total Essence: 15-40
- Artifacts: 3-8

**Daily active play**:
- New devices: 100-200
- Total Signal: 10k-30k
- Total Fragments: 2k-6k
- Total Essence: 50-150
- Artifacts: 5-15

---

## Priority Implementation Order

1. ✅ Rarity calculation (score_manufacturer, score_service_uuids)
2. ✅ Base reward tables (FIRST_CATCH_REWARDS)
3. ✅ RSSI multiplier (get_rssi_multiplier)
4. ✅ First catch vs re-sighting differentiation
5. ⏳ Player wallet (currency storage)
6. ⏳ Artifact detection (is_shield_device, etc.)
7. ⏳ Diversity tracking
8. ⏳ Discovery streaks
9. ⏳ Complete reward calculation
10. ⏳ UI integration

---

## Testing Checklist

- [ ] Common device (iPhone) gives 10-25 Signal
- [ ] Rare device (Fitbit) gives 50-100 Signal
- [ ] Legendary device (SHIELD) gives 200+ Signal and artifact
- [ ] Proximity multiplier works (close = 2x)
- [ ] Re-sighting gives 1-5 Signal (much less than first catch)
- [ ] Diversity bonus increases over time
- [ ] Discovery streak triggers at 3, 5, 10 devices
- [ ] Artifact unlocks grant permanent bonuses
- [ ] Medical device triggers special reward
- [ ] Custom UUID (0x3456) detected as legendary

---

**End of Quick Reference**
