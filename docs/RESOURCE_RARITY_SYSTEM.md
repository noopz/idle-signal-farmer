# BLE Pokédex: Resource & Rarity System Design

**Version**: 1.0
**Date**: 2025-12-23
**Based on**: Real BLE data analysis from 25,150 advertisements

---

## Executive Summary

This document defines a comprehensive resource/rarity system that transforms passive BLE scanning into an engaging collection game. The system rewards proximity, diversity, and discovery while making common encounters meaningful and rare finds SPECIAL.

**Core Philosophy**: Walking through a busy mall should feel rewarding with steady "Signal" currency generation, but discovering a rare medical device, custom UUID service, or Apple AirPods should trigger excitement through special rewards and permanent bonuses.

---

## Table of Contents

1. [Currency System](#1-currency-system)
2. [Rarity Classification](#2-rarity-classification)
3. [RSSI Proximity Multipliers](#3-rssi-proximity-multipliers)
4. [Bonus Multiplier System](#4-bonus-multiplier-system)
5. [Artifact Devices](#5-artifact-devices-permanent-bonuses)
6. [Reward Calculations](#6-reward-calculations)
7. [Real-World Examples](#7-real-world-examples)
8. [Implementation Guidelines](#8-implementation-guidelines)

---

## 1. Currency System

### 1.1 Signal (Common Currency)

**Purpose**: Basic currency earned from all BLE advertisements
**Use Cases**: Upgrades, consumables, cosmetics
**Generation Rate**: 1-10 Signal per advertisement

| Source | Base Signal | Notes |
|--------|-------------|-------|
| Any advertisement | 1 Signal | Baseline reward |
| Named device | +1 Signal | Has device_name field |
| With services | +1 Signal | Advertises ≥1 service UUID |
| Manufacturer data | +1 Signal | Has manufacturer-specific data |
| Strong RSSI (>-60 dBm) | +2 Signal | Proximity bonus |
| Each re-sighting | 1 Signal | Continuous passive income |

**Expected Rate**:
- Busy area: 50-200 Signal/minute
- Quiet area: 5-20 Signal/minute

---

### 1.2 Data Fragments (Rare Currency)

**Purpose**: Rare currency for special upgrades and unlocks
**Use Cases**: Unlock new scanning modes, extended storage, rare cosmetics
**Generation Rate**: Much lower than Signal

| Source | Data Fragments | Condition |
|--------|----------------|-----------|
| New device (first catch) | 10-50 | Based on rarity |
| Rare manufacturer | 5 | Non-Apple/Samsung/Google |
| Custom UUID | 10 | Service UUID not in BT registry |
| High confidence (>80) | 5 | Strong, stable fingerprint |
| Full advertisement parse | 3 | All data fields populated |
| Manufacturer diversity milestone | 25 | Every 5th unique manufacturer |
| Service UUID diversity | 15 | Every 10th unique service |

**Expected Rate**:
- Busy area: 20-100 Data Fragments/hour
- Quiet area: 5-30 Data Fragments/hour

---

### 1.3 Essence (Legendary Currency)

**Purpose**: Ultra-rare currency for endgame content
**Use Cases**: Permanent upgrades, legendary cosmetics, special features
**Generation Rate**: Very low, special conditions only

| Source | Essence | Condition |
|--------|---------|-----------|
| Legendary device (first catch) | 10 | 5-star rarity |
| Epic device (first catch) | 3 | 4-star rarity |
| Collection milestone | 5 | Every 25 unique devices |
| Full manufacturer set | 10 | Collect all major manufacturers |
| Discovery combo | 2 | 5+ new devices within 1 minute |
| Mystery device solved | 5 | Identify unknown manufacturer |

**Expected Rate**:
- Busy area: 5-20 Essence/hour
- Quiet area: 1-5 Essence/hour

---

## 2. Rarity Classification

Based on analysis of 25,150 real BLE advertisements, rarity is calculated from multiple factors:

### 2.1 Rarity Tiers

| Rarity | Stars | % Expected | Description |
|--------|-------|------------|-------------|
| **Common** | ★☆☆☆☆ | 50-60% | Major manufacturers, basic services |
| **Uncommon** | ★★☆☆☆ | 25-30% | Named devices, multiple services |
| **Rare** | ★★★☆☆ | 10-15% | Unique manufacturers, custom data |
| **Epic** | ★★★★☆ | 3-7% | Rare manufacturers, proprietary UUIDs |
| **Legendary** | ★★★★★ | <2% | Extremely unique combinations |

---

### 2.2 Rarity Calculation Formula

```c
uint8_t calculate_rarity(const device_fingerprint_t *fp) {
    int rarity_score = 0;

    // Base scoring
    if (fp->confidence >= 80) rarity_score += 20;
    else if (fp->confidence >= 60) rarity_score += 10;
    else rarity_score += 5;

    // Manufacturer scoring (see Section 2.3)
    rarity_score += score_manufacturer(fp->features.manufacturer_id);

    // Service UUID scoring (see Section 2.4)
    rarity_score += score_service_uuids(&fp->features);

    // Device name scoring
    if (strlen(fp->features.device_name) > 0) rarity_score += 5;

    // Manufacturer data richness
    if (fp->features.manufacturer_data_len > 20) rarity_score += 15;
    else if (fp->features.manufacturer_data_len > 10) rarity_score += 10;
    else if (fp->features.manufacturer_data_len > 0) rarity_score += 5;

    // Convert to 1-5 stars
    if (rarity_score >= 80) return 5;  // Legendary
    if (rarity_score >= 60) return 4;  // Epic
    if (rarity_score >= 40) return 3;  // Rare
    if (rarity_score >= 20) return 2;  // Uncommon
    return 1;                          // Common
}
```

---

### 2.3 Manufacturer Rarity Scoring

Based on real-world frequency analysis:

| Manufacturer | ID | Rarity Score | Frequency in Data | Notes |
|--------------|-----|--------------|-------------------|-------|
| **Common (0-5 points)** |
| Apple | 0x004C | 0 | 21.8% | Most common in urban areas |
| Samsung | 0x0075 | 0 | Common | Android devices |
| Google | 0x00E0 | 0 | Common | Pixel phones, Nest devices |
| Microsoft | 0x0006 | 5 | Uncommon | Surface, Xbox controllers |
| **Uncommon (10-15 points)** |
| Qualcomm | 0x001D | 10 | Low | Chipset-identified devices |
| Intel | 0x0002 | 10 | Low | Laptops, NUCs |
| Sony | 0x0046 | 10 | Low | Headphones, controllers |
| Bose | 0x00D2 | 10 | Low | Audio equipment |
| **Rare (20-30 points)** |
| Fitbit | 0x0310 | 20 | Rare | Fitness trackers |
| Garmin | 0x0087 | 20 | Rare | GPS watches, bike computers |
| Xiaomi | 0x038F | 20 | Rare | Smart home devices |
| Tile | 0xFE2C | 25 | Rare | Tracking devices |
| **Epic (40+ points)** |
| Ruuvi | 0x0499 | 40 | Very Rare | Environmental sensors |
| Nordic Semi | 0x0059 | 35 | Rare | Development kits |
| Medical devices | Various | 50 | Very Rare | Glucose meters, etc. |
| **Legendary (60+ points)** |
| Unknown/Custom | 0x0000 | 60 | 42.8% but diverse | **SEE SECTION 2.6** |
| Industrial | Various | 70 | Extremely Rare | Beacons, sensors |
| 0xFFFF (Invalid) | 0xFFFF | 80 | Suspicious | Privacy devices, SHIELD cluster |

---

### 2.4 Service UUID Rarity Scoring

Based on analysis of 7 unique service UUIDs in dataset:

| UUID Type | Rarity Score | Examples | Frequency |
|-----------|--------------|----------|-----------|
| **Standard Common (0 points)** |
| Generic Access | 0 | 0x1800 | Universal (not in data) |
| Generic Attribute | 0 | 0x1801 | Universal (not in data) |
| Battery Service | 0 | 0x180F | Very Common (not in data) |
| **Standard Uncommon (5-10 points)** |
| Device Information | 10 | 0x180A | 0.7% (Ember Mug) |
| Heart Rate | 10 | 0x180D | Not in data |
| HID | 10 | 0x1812 | Not in data |
| **Standard Rare (15-20 points)** |
| Internet Protocol Support | 15 | 0x1820 | 40.1% (FELLOW518F) |
| Glucose | 20 | 0x1808 | Not in data |
| Pulse Oximeter | 20 | 0x1822 | Not in data |
| **Proprietary Common (10 points)** |
| Google Fast Pair | 10 | 0xFE9F | Not in data |
| Eddystone | 10 | 0xFEAA | Not in data |
| Tile | 15 | 0xFE2C | Not in data |
| **Proprietary Rare (30+ points)** |
| 0xFFEE | 30 | Unknown | 41.1% (PLWF106) |
| 0xFE78 | 35 | Unknown (Acer) | 0.2% |
| 0xFCE0 | 40 | Aranet4 sensor | 0.1% |
| 0xFE03 | 40 | Unknown (Hosiden) | <0.1% |
| **Proprietary Legendary (50+ points)** |
| 0x3456 | 50 | **SHIELD devices** | 17.9% but **7 identical devices** |
| Unregistered < 0x1800 | 60 | True custom services | Rare |
| Multi-proprietary | +20 | Device with 2+ custom UUIDs | Very rare |

---

### 2.5 Special Detection: Apple Continuity

Apple devices (0x004C) have special sub-typing based on manufacturer data:

| Type Byte | Device Type | Rarity Score | Special Reward |
|-----------|-------------|--------------|----------------|
| 0x10 | Nearby Info (iPhone/iPad) | 0 | None (very common) |
| 0x07 | AirPods/Beats | 15 | Audio achievement unlock |
| 0x12 | FindMy (AirTag, etc.) | 25 | Tracker achievement |
| 0x0C | Handoff | 10 | Continuity bonus |
| 0x01 | iBeacon | 20 | Beacon collector bonus |
| Custom | Apple accessories | 30 | Rare Apple gear |

**Key Insight**: In the analyzed data, 100% of Apple advertisements were type 0x10 (Nearby Info). Finding AirPods or AirTags should feel SPECIAL.

---

### 2.6 The Unknown Manufacturer Challenge (0x0000)

**Critical Finding**: 42.8% of advertisements had mfr_id = 0x0000, representing 9 unique devices.

These devices have NO manufacturer data field, which can mean:
1. Simple/cheap IoT devices (mugs, sensors)
2. Privacy-focused devices (Apple without Continuity)
3. Older BLE implementations
4. Custom/DIY devices

**Rarity Strategy for 0x0000 devices**:

```c
uint8_t score_unknown_manufacturer(const fingerprint_features_t *feat) {
    // Default: Unknown is rare
    int score = 60;

    // But reduce if it's just a simple device
    if (feat->service_uuids_16_count == 0 &&
        feat->service_uuids_128_count == 0) {
        score -= 20;  // No services = probably simple device
    }

    // Reduce if it has a generic name
    if (strstr(feat->device_name, "FELLOW") != NULL ||
        strstr(feat->device_name, "Ember") != NULL) {
        score -= 30;  // Known brand without mfr data = uncommon
    }

    // Increase if it has custom services
    if (feat->service_uuids_16_count > 0) {
        // Check if services are custom (not in BT registry)
        for (int i = 0; i < feat->service_uuids_16_count; i++) {
            if (is_custom_uuid(feat->service_uuids_16[i])) {
                score += 20;  // Custom service + no mfr = very interesting
            }
        }
    }

    // Apple device with random MAC and no mfr data = high score
    if (feat->is_random_addr &&
        feat->service_uuids_16_count == 0 &&
        strlen(feat->device_name) == 0) {
        score = 40;  // Likely Apple in privacy mode = Rare
    }

    return score;
}
```

---

### 2.7 The SHIELD Mystery (0x3456 UUID)

**Dataset Anomaly**: 7 devices all named "SHIELD" advertising proprietary UUID 0x3456

| Characteristic | Value | Significance |
|----------------|-------|--------------|
| Devices found | 7 | Cluster pattern |
| Service UUID | 0x3456 | Completely custom |
| Manufacturer ID | 0xFFFF | Invalid/privacy |
| Name | "SHIELD" (all) | Identical naming |
| RSSI range | -81 to -99 dBm | Similar distances |
| Progressive appearance | Over 68 min | Not simultaneous |

**Rarity Classification**: LEGENDARY (5★)
- Custom UUID not in any registry
- Invalid manufacturer ID (deliberate obfuscation)
- Multiple identical instances (suggests rare product line)
- Likely Pokémon GO Plus devices or similar gaming accessories

**Special Reward**: First SHIELD device should grant:
- 100 Signal
- 50 Data Fragments
- 10 Essence
- "Mystery Cluster" achievement unlock
- Permanent +5% Signal bonus when near SHIELD devices

---

## 3. RSSI Proximity Multipliers

RSSI (signal strength) creates dynamic reward scaling based on proximity.

### 3.1 Proximity Tiers

Based on analysis showing:
- Mean RSSI: -80.9 dBm
- Range: -45 dBm (very close) to -98 dBm (distant)
- 43% of signals < -90 dBm (weak/distant)

| Tier | RSSI Range | Multiplier | Distance | Notes |
|------|------------|------------|----------|-------|
| **Touching** | ≥ -40 dBm | 3.0x | <0.5m | Extremely rare, requires deliberate approach |
| **Very Close** | -50 to -40 dBm | 2.5x | 0.5-2m | Close proximity, 3.7% of signals |
| **Close** | -60 to -50 dBm | 2.0x | 2-5m | Near device, 27.0% of signals |
| **Medium** | -70 to -60 dBm | 1.5x | 5-10m | Moderate range |
| **Far** | -80 to -70 dBm | 1.2x | 10-20m | Typical indoor detection |
| **Distant** | -90 to -80 dBm | 1.0x | 20-40m | Weak signal, 26.3% of signals |
| **Very Distant** | < -90 dBm | 0.8x | >40m | Barely detectable, 43.0% of signals |

### 3.2 Proximity Bonus Calculation

```c
float get_rssi_multiplier(int8_t rssi) {
    if (rssi >= -40) return 3.0f;
    if (rssi >= -50) return 2.5f;
    if (rssi >= -60) return 2.0f;
    if (rssi >= -70) return 1.5f;
    if (rssi >= -80) return 1.2f;
    if (rssi >= -90) return 1.0f;
    return 0.8f;
}

// Apply to rewards
int base_signal = calculate_base_signal(fp);
int final_signal = (int)(base_signal * get_rssi_multiplier(rssi));
```

### 3.3 Proximity Achievements

| Achievement | Condition | Reward |
|-------------|-----------|--------|
| Close Encounter | Scan any device at >-40 dBm | 50 Signal, 10 Fragments |
| Proximity Hunter | Scan 10 devices at >-50 dBm | 100 Signal, 25 Fragments, 2 Essence |
| Urban Explorer | Scan 100 devices at <-90 dBm | Unlock "Long Range Scanner" upgrade |
| Signal Master | Scan devices at all RSSI tiers | 500 Signal, 100 Fragments, 10 Essence |

---

## 4. Bonus Multiplier System

Encourage exploration and diversity through cascading bonuses.

### 4.1 Device Diversity Bonuses

**Track unique device types across multiple dimensions**:

| Diversity Type | Milestone | Bonus | Example |
|----------------|-----------|-------|---------|
| Manufacturer Variety | Every 5 unique mfrs | +5% Signal gain | Apple, Samsung, Fitbit, Xiaomi, Ruuvi |
| Service Diversity | Every 10 unique UUIDs | +3% Data Fragments | Heart Rate, HID, Custom services |
| Device Type Variety | Every device type | +2% All currencies | Phone, Watch, Mouse, Sensor |
| Rarity Collection | 1 of each rarity tier | +10% Essence gain | Common through Legendary |
| Geographic Diversity | (Future: GPS-based) | TBD | Different neighborhoods |

**Stack Calculation**:
```c
typedef struct {
    uint8_t manufacturer_count;
    uint8_t service_uuid_count;
    uint8_t device_type_count;
    bool has_all_rarities;
} diversity_stats_t;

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

### 4.2 New Device Discovery Streaks

**Reward consecutive new discoveries**:

| Streak | New Devices | Bonus | Reset Condition |
|--------|-------------|-------|-----------------|
| Discovery | 3 in 5 min | +50% Signal for streak | 5 min timeout |
| Hot Streak | 5 in 10 min | +100% Signal, +50% Fragments | 10 min timeout |
| Exploration Frenzy | 10 in 15 min | +200% All currencies | 15 min timeout |
| Legendary Spree | 3 Epic/Legendary in 1 hour | +50 Essence | 1 hour timeout |

**Implementation**:
```c
typedef struct {
    int64_t timestamps[10];  // Last 10 discovery times
    uint8_t count;
    uint8_t current_streak;
} discovery_streak_t;

void update_discovery_streak(discovery_streak_t *streak, int64_t now) {
    // Shift array and add new timestamp
    memmove(&streak->timestamps[1], &streak->timestamps[0],
            sizeof(int64_t) * 9);
    streak->timestamps[0] = now;

    // Count discoveries in last 5 minutes
    int recent_count = 0;
    for (int i = 0; i < 10 && (now - streak->timestamps[i]) < 5*60*1000000; i++) {
        recent_count++;
    }

    // Update streak
    if (recent_count >= 3) {
        streak->current_streak = recent_count;
    } else {
        streak->current_streak = 0;
    }
}
```

---

### 4.3 Rare Manufacturer Bonuses

**Special bonuses for non-mainstream manufacturers**:

| Event | Manufacturer Type | Signal | Fragments | Essence |
|-------|-------------------|--------|-----------|---------|
| First rare mfr | Score ≥20 | +50 | +20 | +2 |
| First epic mfr | Score ≥40 | +100 | +50 | +5 |
| First legendary mfr | Score ≥60 | +200 | +100 | +10 |
| Complete "Big 3" | Apple, Samsung, Google | +100 | +30 | - |
| Complete audio set | Bose, Sony, Beats | +150 | +40 | +3 |
| Complete fitness set | Fitbit, Garmin, Polar | +200 | +60 | +5 |
| Medical device | Any medical UUID | +300 | +100 | +10 |

---

### 4.4 Custom UUID Mastery

**Bonus for discovering proprietary/undocumented services**:

| Achievement | Condition | Reward | Notes |
|-------------|-----------|--------|-------|
| Custom Service Found | First proprietary UUID | +50 Fragments | One-time |
| Protocol Researcher | 5 proprietary UUIDs | +100 Fragments, +5 Essence | Achievement |
| Reverse Engineer | 10 proprietary UUIDs | Unlock "Protocol Analyzer" tool | Rare |
| UUID Hunter | 25 proprietary UUIDs | +500 Fragments, +20 Essence | Very rare |

**What counts as "proprietary/custom"**:
- Service UUIDs NOT in Bluetooth SIG registry
- UUIDs in vendor-reserved ranges (0xFE00-0xFEFF, 0xFC00-0xFDFF)
- Completely custom UUIDs like 0x3456 (SHIELD devices)

---

## 5. Artifact Devices (Permanent Bonuses)

Certain ultra-rare devices grant **permanent** passive bonuses to all future scanning.

### 5.1 Artifact Definition

An artifact is a device that:
1. Has rarity score ≥ 70 (Legendary tier)
2. Meets special criteria (see table below)
3. Is caught for the FIRST time (subsequent sightings don't grant new bonuses)

### 5.2 Artifact Types and Bonuses

Based on real-world data patterns:

| Artifact Name | Trigger Condition | Permanent Bonus | Lore |
|---------------|-------------------|-----------------|------|
| **SHIELD Prototype** | First SHIELD device (0x3456 UUID) | +5% Signal from all devices | "An mysterious gaming device from the ancients" |
| **SHIELD Trinity** | Collect 3+ SHIELD devices | +10% Data Fragments globally | "The power of three unlocks hidden potential" |
| **Apple Core** | Collect Apple devices with 3+ different type bytes | +5% currency from Apple devices | "Master of the ecosystem" |
| **Medical Monitor** | Any device with medical UUID (glucose, heart rate, etc.) | +15% currency from health devices | "Guardian of wellness" |
| **Environmental Oracle** | Aranet4 or similar CO₂/temp sensor | Unlock "Environmental Stats" screen | "Reader of the invisible" |
| **Unknown Entity** | 0x0000 manufacturer with custom UUID | +10% currency from unknown devices | "One who sees through the void" |
| **Beacon Master** | iBeacon device | +20% Signal when stationary | "Marking your territory" |
| **Privacy Phantom** | 0xFFFF manufacturer device | +5% Essence gain | "Embracing anonymity" |
| **IPv6 Pioneer** | Internet Protocol Support service (0x1820) | +8% Signal from IoT devices | "Bridging protocols" |
| **Audio Sage** | Collect 5+ different audio devices | +10% Signal from audio devices | "Master of sound" |
| **Fitness Fanatic** | Collect 3+ fitness brands | +1% All currencies per 1000 steps | "The active collector" |
| **The Collector** | 100 unique devices | +10% All currencies | "Dedication rewarded" |
| **Legendary Finder** | Collect 10 legendary devices | +20% Essence gain | "Seeker of myths" |

### 5.3 Artifact Display

Artifacts should:
- Appear in a special "Artifacts" tab in the collection
- Show their permanent bonus effect
- Display total cumulative bonus from all artifacts
- Have special visual effects (gold border, particle effects)
- Play unique sound when first discovered

---

## 6. Reward Calculations

### 6.1 First Catch Rewards Formula

When catching a device for the FIRST time:

```c
typedef struct {
    uint16_t signal;
    uint16_t data_fragments;
    uint16_t essence;
} reward_t;

reward_t calculate_first_catch_reward(const device_fingerprint_t *fp, int8_t rssi) {
    reward_t reward = {0};

    // Base rewards by rarity
    const uint16_t base_signal[] = {10, 25, 50, 100, 200};        // 1-5 stars
    const uint16_t base_fragments[] = {5, 10, 20, 40, 80};        // 1-5 stars
    const uint16_t base_essence[] = {0, 0, 1, 3, 10};             // 1-5 stars

    uint8_t rarity = fp->confidence;  // Assuming rarity 1-5 stored in confidence

    reward.signal = base_signal[rarity - 1];
    reward.data_fragments = base_fragments[rarity - 1];
    reward.essence = base_essence[rarity - 1];

    // Apply RSSI multiplier
    float rssi_mult = get_rssi_multiplier(rssi);
    reward.signal = (uint16_t)(reward.signal * rssi_mult);
    reward.data_fragments = (uint16_t)(reward.data_fragments * rssi_mult);

    // Diversity multipliers
    diversity_stats_t div_stats;
    get_diversity_stats(&div_stats);
    float div_mult = calculate_diversity_multiplier(&div_stats);

    reward.signal = (uint16_t)(reward.signal * div_mult);
    reward.data_fragments = (uint16_t)(reward.data_fragments * div_mult);
    reward.essence = (uint16_t)(reward.essence * div_mult);

    // Discovery streak bonus
    if (current_streak >= 10) {
        reward.signal *= 3;
        reward.data_fragments *= 2;
        reward.essence *= 2;
    } else if (current_streak >= 5) {
        reward.signal *= 2;
        reward.data_fragments = (uint16_t)(reward.data_fragments * 1.5);
    } else if (current_streak >= 3) {
        reward.signal = (uint16_t)(reward.signal * 1.5);
    }

    // Artifact passive bonuses
    float artifact_mult = get_total_artifact_multiplier();
    reward.signal = (uint16_t)(reward.signal * artifact_mult);
    reward.data_fragments = (uint16_t)(reward.data_fragments * artifact_mult);
    reward.essence = (uint16_t)(reward.essence * artifact_mult);

    return reward;
}
```

---

### 6.2 Re-Sighting Rewards

When encountering an ALREADY COLLECTED device:

```c
reward_t calculate_resighting_reward(const creature_record_t *creature, int8_t rssi) {
    reward_t reward = {0};

    // Base: Much lower than first catch
    reward.signal = 1;  // Minimum

    // Bonus for proximity (encourage getting close to known devices)
    if (rssi >= -50) {
        reward.signal += 5;  // Very close
        reward.data_fragments += 1;
    } else if (rssi >= -60) {
        reward.signal += 3;  // Close
    } else if (rssi >= -70) {
        reward.signal += 1;  // Medium
    }

    // Bonus for rare creatures (worth more to re-encounter)
    if (creature->rarity >= 4) {
        reward.signal += 5;
        reward.data_fragments += 2;
    } else if (creature->rarity >= 3) {
        reward.signal += 2;
        reward.data_fragments += 1;
    }

    // Diminishing returns (cap daily earnings per device)
    uint16_t sightings_today = get_sightings_today(creature->hash);
    if (sightings_today >= 100) {
        reward.signal = 0;  // Cap reached
    } else if (sightings_today >= 50) {
        reward.signal = (reward.signal + 1) / 2;  // 50% reduction
    }

    // Apply artifact bonuses
    float artifact_mult = get_total_artifact_multiplier();
    reward.signal = (uint16_t)(reward.signal * artifact_mult);

    return reward;
}
```

---

### 6.3 Special Event Multipliers

**Time-based bonuses to encourage regular play**:

| Event | Condition | Multiplier | Duration |
|-------|-----------|------------|----------|
| **Happy Hour** | Every 4 hours | 2x Signal | 30 minutes |
| **Rush Hour** | Weekday 7-9am, 5-7pm | 1.5x All currencies | Real commute times |
| **Weekend Explorer** | Saturday/Sunday | 1.3x Fragments | All day |
| **Night Owl** | 10pm - 6am | 1.5x Essence | Late night |
| **First Scan of Day** | Daily reset | 5x rewards | First catch only |
| **Challenge Mode** | User-activated | 3x rewards, -50% scan range | 15 min, 1/day |

---

## 7. Real-World Examples

Based on actual devices from the 25,150 advertisement dataset:

### 7.1 Common Devices (★☆☆☆☆)

#### Example 1: iPhone (Apple Nearby Info)
**Fingerprint**:
- Manufacturer: 0x004C (Apple)
- Type: 0x10 (Nearby Info)
- Name: (empty)
- RSSI: -90 dBm (distant)

**Rarity Calculation**:
- Manufacturer score: 0 (extremely common)
- Service score: 0 (no services advertised)
- Data richness: 5 (has manufacturer data)
- Confidence: 70
- **Total: 20 → 1 star (Common)**

**Rewards**:
- First catch: 10 Signal, 5 Fragments
- With -90 dBm: 10 × 1.0 = **10 Signal, 5 Fragments**
- Re-sighting: 1 Signal

**Player Experience**: "Found an iPhone. Basic, but it's currency."

---

#### Example 2: FELLOW518F (Smart Mug)
**Fingerprint**:
- Manufacturer: 0x0000 (no manufacturer data)
- Service: 0x1820 (IPv6 over BLE)
- Name: "FELLOW518F"
- RSSI: -65 dBm (close)

**Rarity Calculation**:
- Manufacturer score: 30 (unknown, but named product = reduced)
- Service score: 15 (IPv6 service = uncommon)
- Data richness: 5 (has name, service)
- Confidence: 75
- **Total: 55 → 3 stars (Rare)**

**Rewards**:
- First catch: 50 Signal, 20 Fragments, 1 Essence
- With -65 dBm: 50 × 1.5 = **75 Signal, 30 Fragments, 1 Essence**
- Artifact unlock: "IPv6 Pioneer" (+8% Signal from IoT devices)

**Player Experience**: "Nice! A smart mug with IPv6. That's actually kinda rare. And I got a permanent bonus!"

---

### 7.2 Uncommon Devices (★★☆☆☆)

#### Example 3: Ember Ceramic Mug
**Fingerprint**:
- Manufacturer: 0x03C1 (Ember Technologies)
- Service: 0x180A (Device Information)
- Name: "Ember Ceramic Mug"
- RSSI: -58 dBm (very close)

**Rarity Calculation**:
- Manufacturer score: 10 (niche brand)
- Service score: 10 (Device Info service)
- Data richness: 10 (name + service + mfr data)
- Confidence: 80
- **Total: 50 → 2 stars (Uncommon)**

**Rewards**:
- First catch: 25 Signal, 10 Fragments
- With -58 dBm: 25 × 2.0 = **50 Signal, 20 Fragments**

**Player Experience**: "A temperature-controlled mug! Close by. Solid find."

---

### 7.3 Rare Devices (★★★☆☆)

#### Example 4: Aranet4 CO₂ Sensor
**Fingerprint**:
- Manufacturer: 0x0702 (SAP SE / reseller)
- Service: 0xFCE0 (proprietary sensor data)
- Name: "Aranet4 24C22"
- RSSI: -72 dBm (medium)

**Rarity Calculation**:
- Manufacturer score: 15 (uncommon)
- Service score: 40 (proprietary environmental service)
- Data richness: 15 (full data)
- Confidence: 85
- **Total: 75 → 4 stars (Epic)**

**Rewards**:
- First catch: 100 Signal, 40 Fragments, 3 Essence
- With -72 dBm: 100 × 1.2 = **120 Signal, 48 Fragments, 3 Essence**
- Artifact unlock: "Environmental Oracle" (unlocks env stats screen)
- Custom UUID bonus: +50 Fragments

**Total**: **120 Signal, 98 Fragments, 3 Essence + Artifact**

**Player Experience**: "Whoa! A CO₂ sensor with custom protocols! This is special. I unlocked a new screen!"

---

### 7.4 Epic Devices (★★★★☆)

#### Example 5: SHIELD Device (0x3456 UUID)
**Fingerprint**:
- Manufacturer: 0xFFFF (invalid/privacy)
- Service: 0x3456 (completely custom, undocumented)
- Name: "SHIELD"
- RSSI: -83 dBm (distant)

**Rarity Calculation**:
- Manufacturer score: 80 (0xFFFF = extremely suspicious/rare)
- Service score: 50 (custom UUID not in registry)
- Data richness: 10 (name + service)
- Confidence: 90
- **Total: 140 → 5 stars (Legendary)**

**Rewards**:
- First catch: 200 Signal, 80 Fragments, 10 Essence
- With -83 dBm: 200 × 1.0 = **200 Signal, 80 Fragments, 10 Essence**
- Artifact unlock: "SHIELD Prototype" (+5% Signal globally)
- Custom UUID bonus: +50 Fragments
- Mystery device bonus: +5 Essence

**Total**: **200 Signal, 130 Fragments, 15 Essence + Artifact**

**Player Experience**: "LEGENDARY! What IS this thing?! SHIELD... gaming device? The mystery makes it so cool! And now I get +5% Signal forever!"

---

### 7.5 Legendary Devices (★★★★★)

#### Example 6: Medical Glucose Meter (Hypothetical)
**Fingerprint**:
- Manufacturer: 0x0123 (medical device manufacturer)
- Service: 0x1808 (Glucose Service)
- Service: 0x180F (Battery Service)
- Service: Custom 0xABCD (proprietary data)
- Name: "Dexcom G6"
- RSSI: -55 dBm (very close)

**Rarity Calculation**:
- Manufacturer score: 50 (medical = very rare)
- Service score: 20 (Glucose) + 40 (proprietary) = 60
- Data richness: 20 (multiple services, full data)
- Confidence: 95
- **Total: 155 → 5 stars (Legendary)**

**Rewards**:
- First catch: 200 Signal, 80 Fragments, 10 Essence
- With -55 dBm: 200 × 2.5 = **500 Signal, 200 Fragments, 25 Essence**
- Artifact unlock: "Medical Monitor" (+15% from health devices)
- Medical device bonus: +300 Signal, +100 Fragments, +10 Essence
- Custom UUID bonus: +50 Fragments

**Total**: **800 Signal, 350 Fragments, 35 Essence + Artifact**

**Player Experience**: "OH MY GOD! A MEDICAL DEVICE! These are ultra-rare! This is the jackpot! I feel like I found a shiny Pokémon!"

---

## 8. Implementation Guidelines

### 8.1 Core Functions to Implement

```c
// In components/rewards/ (new component)

typedef struct {
    uint16_t signal;
    uint16_t data_fragments;
    uint16_t essence;
    bool is_artifact;
    char artifact_name[32];
} scan_reward_t;

/**
 * Calculate rewards for a new device scan
 * Returns total currency earned and any artifacts unlocked
 */
scan_reward_t rewards_calculate_scan(
    const device_fingerprint_t *fp,
    int8_t rssi,
    bool is_first_catch
);

/**
 * Get current total artifact multiplier
 */
float rewards_get_artifact_multiplier(void);

/**
 * Check if device qualifies as artifact
 */
bool rewards_check_artifact(const device_fingerprint_t *fp);

/**
 * Get diversity stats for bonuses
 */
void rewards_get_diversity_stats(diversity_stats_t *stats);

/**
 * Update discovery streak
 */
void rewards_update_discovery_streak(int64_t timestamp);

/**
 * Apply time-based event multipliers
 */
float rewards_get_event_multiplier(void);
```

---

### 8.2 Integration Points

**1. In `fingerprint_process_scan()`**:
```c
bool fingerprint_process_scan(const ble_scan_result_t *scan) {
    // ... existing fingerprint calculation ...

    // NEW: Calculate rewards
    bool is_new = !creature_storage_exists(fp.hash);
    scan_reward_t reward = rewards_calculate_scan(&fp, scan->rssi, is_new);

    // Award currencies
    player_add_signal(reward.signal);
    player_add_data_fragments(reward.data_fragments);
    player_add_essence(reward.essence);

    // Check for artifacts
    if (reward.is_artifact) {
        artifacts_unlock(reward.artifact_name);
        // Show special artifact UI
        ui_show_artifact_unlock(reward.artifact_name);
    }

    // Update discovery streak
    if (is_new) {
        rewards_update_discovery_streak(esp_timer_get_time());
    }

    return is_new;
}
```

**2. In `creature_storage_add()`**:
```c
esp_err_t creature_storage_add(const device_fingerprint_t *fp) {
    // ... existing storage logic ...

    // NEW: Update diversity stats
    rewards_update_diversity(fp);

    return ESP_OK;
}
```

**3. In UI (screen_catch.c)**:
```c
void screen_catch_show_reward(const scan_reward_t *reward) {
    // Display earned currencies with animations
    lv_label_set_text_fmt(signal_label, "+%d Signal", reward->signal);
    if (reward->data_fragments > 0) {
        lv_label_set_text_fmt(frag_label, "+%d Data Fragments",
                              reward->data_fragments);
    }
    if (reward->essence > 0) {
        lv_label_set_text_fmt(essence_label, "+%d Essence ✨",
                              reward->essence);
    }

    // Special artifact notification
    if (reward->is_artifact) {
        show_artifact_unlock_animation(reward->artifact_name);
    }
}
```

---

### 8.3 Storage Requirements

**New NVS entries needed**:
```c
// Player currency balances
nvs_set_u32(handle, "signal", signal_balance);
nvs_set_u32(handle, "fragments", fragments_balance);
nvs_set_u32(handle, "essence", essence_balance);

// Diversity tracking
nvs_set_blob(handle, "manufacturers", manufacturer_ids, count);
nvs_set_blob(handle, "services", service_uuids, count);
nvs_set_u8(handle, "device_types", device_type_bitfield);

// Artifacts unlocked (bitfield or array)
nvs_set_u32(handle, "artifacts", artifact_bitfield);

// Discovery streak
nvs_set_blob(handle, "streak_timestamps", timestamps, sizeof(timestamps));
```

---

### 8.4 Balancing Guidelines

**Expected progression** (based on 15-minute mall walk):

| Time | New Devices | Signal | Fragments | Essence | Artifacts |
|------|-------------|--------|-----------|---------|-----------|
| 5 min | 5-10 | 150-300 | 20-50 | 0-2 | 0-1 |
| 15 min | 15-30 | 500-1200 | 80-200 | 3-8 | 1-3 |
| 1 hour | 50-100 | 2000-5000 | 400-1000 | 15-40 | 3-8 |
| Daily | 100-200 | 10k-30k | 2k-6k | 50-150 | 5-15 |

**Spending sinks** (to be designed):
- Signal: Common upgrades (storage +10 slots = 1000 Signal)
- Fragments: Rare upgrades (extended range = 5000 Fragments)
- Essence: Legendary upgrades (analyze mode = 10000 Essence)

---

### 8.5 Display Integration

**On catch screen**:
```
┌─────────────────────────────────┐
│     NEW ENTRY! #048             │
│                                 │
│    ╔═══════════════════╗        │
│    ║  Aranet4 24C22    ║        │
│    ║  ★★★★☆ EPIC       ║        │
│    ╚═══════════════════╝        │
│                                 │
│  REWARDS:                       │
│  +120 Signal 🔋                 │
│  +98 Data Fragments 📊          │
│  +3 Essence ✨                  │
│                                 │
│  🏆 ARTIFACT UNLOCKED!          │
│  "Environmental Oracle"         │
│  → Unlocks Env Stats screen     │
│                                 │
│  BONUSES ACTIVE:                │
│  • Proximity: +20% (close)      │
│  • Diversity: +15% (15 mfrs)    │
│  • Artifacts: +13% (3 unlocked) │
│                                 │
│  [ NEXT → ]                     │
└─────────────────────────────────┘
```

**On stats screen**:
```
┌─────────────────────────────────┐
│       COLLECTION STATS          │
│                                 │
│  CURRENCIES:                    │
│  🔋 Signal:          12,450     │
│  📊 Data Fragments:   3,280     │
│  ✨ Essence:            127     │
│                                 │
│  BONUSES:                       │
│  Diversity:    +25%             │
│  Artifacts:    +18%             │
│  Event:        +50% (Happy Hour)│
│  TOTAL:        +93% 🎉          │
│                                 │
│  ARTIFACTS (5):                 │
│  • SHIELD Prototype    +5% 🔋  │
│  • IPv6 Pioneer        +8% 🔋  │
│  • Environmental Oracle 🌡️     │
│  • Medical Monitor     +15% ❤️ │
│  • The Collector       +10% ⭐ │
│                                 │
│  DISCOVERY STREAK: 7 🔥         │
│  Next bonus at 10!              │
└─────────────────────────────────┘
```

---

## 9. Summary

This resource/rarity system transforms passive BLE scanning into an engaging, rewarding experience:

✅ **Three-tier currency system** (Signal, Fragments, Essence) creates progression depth

✅ **Dynamic rarity calculation** based on real-world BLE data frequencies makes discoveries feel earned

✅ **RSSI proximity multipliers** encourage active exploration (get close = more rewards)

✅ **Diversity bonuses** reward exploration breadth (collect all the manufacturers!)

✅ **Artifact system** provides long-term goals and permanent progression

✅ **Discovery streaks** create exciting "hot streak" moments

✅ **Special cases** (SHIELD devices, medical equipment, custom UUIDs) feel LEGENDARY

The system is balanced so:
- **Common encounters** (iPhones, generic IoT) = steady income, satisfying baseline
- **Rare finds** (Fitbit, custom services) = excitement, meaningful bonuses
- **Legendary discoveries** (medical devices, SHIELD cluster) = unforgettable moments, permanent power-ups

**Implementation Priority**:
1. Core currency system (Signal, Fragments, Essence)
2. Basic rarity calculation
3. RSSI proximity multipliers
4. First-catch vs re-sighting differentiation
5. Artifact system
6. Diversity tracking
7. Discovery streaks
8. Time-based events

This system makes every scan meaningful while reserving true excitement for genuinely rare and interesting BLE devices.
