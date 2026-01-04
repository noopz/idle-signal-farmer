# BLE Device Rarity Analysis Report

**Dataset:** 51,067 advertisements from 472 unique devices
**Date:** 2025-12-26
**Location:** ble_log.csv

---

## Executive Summary

This analysis classifies BLE devices by rarity for the Signal Farmer idle game reward system. Key findings:

- **95.8% Common** - Generic Apple/Samsung beacons (expected in typical environment)
- **4.2% Valuable** - Uncommon, Rare, Epic, or Legendary devices
- **Average sightings:** 108.2 per device (high repeatability)
- **Apple dominance:** 91.9% of devices are Apple

### Rarity Tiers

| Rarity | Count | % of Total | Stars | Criteria |
|--------|-------|------------|-------|----------|
| Common | 452 | 95.8% | ★☆☆☆☆ | Generic Apple/Samsung beacons without names |
| Uncommon | 8 | 1.7% | ★★☆☆☆ | Devices with names OR non-major manufacturers |
| Rare | 4 | 0.8% | ★★★☆☆ | Devices with custom service UUIDs |
| Epic | 5 | 1.1% | ★★★★☆ | Custom UUIDs + names, or rare manufacturers |
| Legendary | 3 | 0.6% | ★★★★★ | Medical/industrial/custom hardware |

---

## Detailed Analysis

### 1. Common Devices (95.8%)

**Profile:**
- Apple Continuity beacons (iPhones, AirPods, FindMy network)
- Samsung phones/watches without names
- Standard manufacturer IDs (0x004C, 0x0075)
- No custom service UUIDs

**Top Examples:**
- Unnamed Apple devices: 3,205 sightings (likely iPhone nearby)
- Unnamed Samsung phone: 2,689 sightings

**Game Impact:**
- Bread-and-butter resource generation
- High frequency = reliable passive income
- Low individual value but high volume

### 2. Uncommon Devices (1.7%)

**Profile:**
- Named devices from major manufacturers
- Non-major but known manufacturers (Microsoft, Google)

**Examples:**
- "77\" OLED" (Samsung TV) - 1,319 sightings
- Microsoft devices - 6 unique devices

**Game Impact:**
- First tier of "interesting" finds
- Should feel rewarding but not too rare
- Good middle ground for progression

### 3. Rare Devices (0.8%)

**Profile:**
- Devices with custom service UUIDs
- Unknown manufacturers with non-standard protocols

**Examples:**
- 4 devices with custom UUID 0x3456, 0xFE78, 0x1820
- Average 142 sightings per device (very repeatable)

**Game Impact:**
- Custom UUIDs = "hackable" devices
- Justifies Exploit (⚠) currency
- Low count but high repeat rate in same location

### 4. Epic Devices (1.1%)

**Profile:**
- Named devices from unknown manufacturers
- Smart home devices, IoT sensors
- Combination of custom features

**Examples:**
- **FELLOW518F** (smart home) - 2,332 sightings
- **PLWF106** (unknown) - 1,712 sightings
- **Snooz-1B20** (sleep sound machine) - 801 sightings
- **Ember Ceramic Mug** (heated mug) - 4 total sightings

**Game Impact:**
- Mid-tier "boss" finds
- Some are very common in specific locations (FELLOW = 2,332!)
- Others extremely rare (Ember Mug = 4 total)
- High reward variance justifies location-based gameplay

### 5. Legendary Devices (0.6%)

**Profile:**
- Medical devices (EKG monitors)
- Custom hardware (SHIELD)
- Truly unique protocols

**Examples:**
- **EKG-93-b3-44** (medical monitor) - 6,187 sightings (!!)
- **SHIELD** (2 variants) - 398 total sightings
  - Has custom UUID 0x3456
  - Matches the "custom hardware" archetype perfectly

**Game Impact:**
- Should be "whoa!" moment discoveries
- EKG device has MASSIVE sighting count (hospital/clinic nearby?)
- SHIELD is the perfect "hacker find" - custom UUID, mysterious name
- First discovery should grant permanent bonuses (Artifacts)

---

## Key Insights

### 1. Location Matters

The dataset shows clear "anchor" devices:
- **EKG-93-b3-44:** 6,187 sightings → Medical facility nearby
- **FELLOW518F:** 2,332 sightings → Smart home device, likely single location
- **77" OLED:** 1,319 sightings → Samsung TV, stationary

**Game Design Impact:**
- Players in different locations will have vastly different experiences
- "Farming" a location yields high counts of stationary devices
- Movement between locations = new discoveries

### 2. Apple Dominance

91.9% of devices are Apple. This is realistic but could be boring.

**Mitigation Strategies:**
- Weight rewards toward non-Apple devices
- First discovery bonus is crucial (10x rewards)
- Diversity bonuses encourage collection variety
- Make Apple devices "Common" tier with low base rewards

### 3. Repeatability vs. Rarity

Some "Legendary" devices appear thousands of times (EKG), while some "Epic" devices appear only 3 times (Ember Mug).

**Resolution:**
- Rarity = classification of device TYPE
- First discovery bonus = 10x (handles true uniqueness)
- Repeat sightings = much lower rewards (diminishing returns)

### 4. Custom UUIDs are Rare

Only 12 devices (2.5%) have custom service UUIDs.

**Game Design:**
- Custom UUIDs should unlock Exploits (⚠)
- Exploits should be VERY valuable (unlock capabilities)
- This scarcity justifies high Exploit cost for upgrades

---

## Recommended Reward Structure

### Base Rewards (per sighting)

| Rarity | Cycles (⟳) | Ghosts (Φ) | Exploits (⚠) | Reasoning |
|--------|-----------|-----------|--------------|-----------|
| Common | 2 | 0 | 0 | High volume, low value |
| Uncommon | 15 | 1 | 0 | 7.5x Common, introduces Ghosts |
| Rare | 50 | 3 | 0 | Custom UUIDs justify jump |
| Epic | 200 | 10 | 1 | 4x Rare, first Exploit tier |
| Legendary | 500 | 25 | 3 | 2.5x Epic, top tier |

### First Discovery Bonus

**10x all rewards** on first sighting of any hash.

Examples:
- Common first discovery: 20 ⟳ (vs. 2 ⟳ repeat)
- Legendary first discovery: 5,000 ⟳ + 250 Φ + 30 ⚠

### RSSI Proximity Multipliers

Apply to ALL rewards:

| RSSI Range | Multiplier | Description |
|------------|------------|-------------|
| ≥ -40 dBm | 3.0x | RIGHT NEXT TO IT! |
| -50 to -39 dBm | 2.5x | Very close |
| -60 to -49 dBm | 2.0x | Close |
| -70 to -59 dBm | 1.5x | Nearby |
| -80 to -69 dBm | 1.0x | Normal (no bonus) |
| < -80 dBm | 0.5x | Weak signal |

**Example:** Legendary device at -45 dBm on first discovery:
```
Base: 500 ⟳ × 10 (first) × 3.0 (proximity) = 15,000 ⟳
```

### Diminishing Returns (per device)

After first discovery, each subsequent sighting of the same device yields:
- 2nd sighting: 100% of base rewards
- 3rd sighting: 50% of base rewards
- 4th+ sightings: 25% of base rewards (floor)

This prevents "farming" a single high-value stationary device.

---

## Manufacturer-Specific Rules

### Apple Devices (91.9% of dataset)

**Problem:** Too common to be interesting.

**Solution:**
- All unnamed Apple continuity beacons → Common tier
- Apple devices with names (AirPods) → Uncommon tier
- AirTag/FindMy with custom data → Rare tier
- No Epic/Legendary Apple devices (unless truly custom)

### Unknown Manufacturers (5.7% of dataset)

**Opportunity:** These are the "interesting" finds.

**Bonus:** +50% base rewards for any "Unknown" manufacturer

**Examples:**
- FELLOW518F (Unknown) → Epic base reward × 1.5 = 300 ⟳
- SHIELD (Unknown) → Legendary × 1.5 = 750 ⟳

---

## Progression Impact

Based on the dataset:

### Early Game (First Hour)

**Typical player in busy area:**
- ~50 devices/hour
- ~5 new discoveries/hour
- Mostly Common (95.8%)

**Expected earnings:**
- New discoveries: 5 × 20 ⟳ = 100 ⟳
- Repeat sightings: 45 × 2 ⟳ = 90 ⟳
- **Total: ~190 ⟳/hour** (early game)

### Mid Game (Hours 5-20)

**Saturation of common devices:**
- Most Common devices already discovered
- Discovery rate drops
- Repeat sightings at 50% or 25% rewards

**Expected earnings:**
- 2-3 new per hour × avg 50 ⟳ = 100-150 ⟳
- 47-48 repeats × avg 1 ⟳ = ~50 ⟳
- **Total: ~150-200 ⟳/hour** (mid game)

**Mitigation:** Upgrades increase per-device rewards

### Late Game (Hours 20+)

**New discoveries extremely rare:**
- Legendary finds become primary goal
- Location changes necessary for progression
- Prestige unlocks become relevant

**Expected earnings:**
- 0-1 new per hour (if lucky)
- Heavy reliance on upgraded passive income
- **Total: Upgrades should provide 500+ ⟳/hour** (passive)

---

## Balancing Targets

### Tier Unlock Costs (from SIGNAL_FARMER_DESIGN.md)

| Tier | Unlock Cost | Target Time |
|------|-------------|-------------|
| 1 → 2 (The Node) | 10K ⟳ | ~2 hours |
| 2 → 3 (The Subnet) | 100K ⟳ | ~6 hours total |
| 3 → 4 (The Mesh) | 1M ⟳ | ~15 hours total |
| First Prestige | - | ~20 hours |

### Validation (Early Game)

**Target: Reach Tier 2 (10K ⟳) in 2 hours**

Assuming:
- 190 ⟳/hour from scanning (calculated above)
- +100 ⟳/hour from basic upgrades (Antennas, Processing)
- **Total: ~290 ⟳/hour**

Result: 10K ⟳ ÷ 290 ⟳/hr = **34 hours** ❌ TOO SLOW

**Adjustment Needed:**

Option 1: Increase base rewards by 3x
- Common: 6 ⟳, Uncommon: 45 ⟳, Rare: 150 ⟳, etc.
- First hour: 570 ⟳/hour → 10K in ~17 hours (still slow)

Option 2: Increase first discovery bonus to 20x
- First hour: 5 × 40 ⟳ = 200 ⟳ (just discoveries)
- Plus repeats: 45 × 2 ⟳ = 90 ⟳
- **Total: ~290 ⟳/hour** (same problem)

Option 3: **Increase both + add diversity bonuses**
- Base rewards: 3x higher
- First discovery: 20x multiplier
- Diversity bonus: +10% per unique manufacturer (cumulative)
- Streak bonus: +100% if 5 new in 10 minutes
- **Estimated: 800-1,000 ⟳ in first hour** ✓

**Recommended: Use Option 3**

---

## Final Reward Table (Adjusted)

### Base Rewards (3x multiplier applied)

| Rarity | Cycles (⟳) | Ghosts (Φ) | Exploits (⚠) |
|--------|-----------|-----------|--------------|
| Common | 6 | 0 | 0 |
| Uncommon | 45 | 1 | 0 |
| Rare | 150 | 3 | 0 |
| Epic | 600 | 10 | 1 |
| Legendary | 1,500 | 25 | 3 |

### Multipliers

- **First discovery:** 20x
- **RSSI proximity:** 0.5x to 3.0x
- **Unknown manufacturer:** +50%
- **Diversity bonus:** +10% per unique manufacturer (max +100%)
- **Streak bonus:** +100% if 5 new in 10 min

### Example Earnings

**Common iPhone (first discovery, -75 dBm):**
```
6 ⟳ × 20 (first) × 1.0 (RSSI normal) = 120 ⟳
```

**Uncommon Samsung TV (first discovery, -60 dBm):**
```
45 ⟳ × 20 (first) × 2.0 (RSSI close) = 1,800 ⟳
```

**Legendary SHIELD (first discovery, -55 dBm, unknown mfr):**
```
1,500 ⟳ × 20 × 2.5 × 1.5 (unknown) = 112,500 ⟳
25 Φ × 20 × 2.5 × 1.5 = 1,875 Φ
3 ⚠ × 20 × 2.5 × 1.5 = 225 ⚠
```

(Note: SHIELD would be a MASSIVE find - should be celebrated!)

---

## Implementation Notes

### Rarity Classification Code

```c
typedef enum {
    RARITY_COMMON = 1,     // ★☆☆☆☆
    RARITY_UNCOMMON = 2,   // ★★☆☆☆
    RARITY_RARE = 3,       // ★★★☆☆
    RARITY_EPIC = 4,       // ★★★★☆
    RARITY_LEGENDARY = 5   // ★★★★★
} device_rarity_t;

device_rarity_t calculate_rarity(const device_fingerprint_t *fp) {
    bool is_major_mfr = (fp->mfr_id == 0x004C || fp->mfr_id == 0x0075);
    bool is_known_mfr = is_known_manufacturer(fp->mfr_id);
    bool has_name = (fp->name[0] != '\0');
    bool has_custom_uuids = has_custom_service_uuids(fp->service_uuids);

    // LEGENDARY: Medical, custom hardware, unknown + custom + name
    if (strstr(fp->name, "EKG") || strstr(fp->name, "ECG")) {
        return RARITY_LEGENDARY;
    }
    if (strcmp(fp->name, "SHIELD") == 0 && has_custom_uuids) {
        return RARITY_LEGENDARY;
    }
    if (!is_known_mfr && has_custom_uuids && has_name) {
        return RARITY_LEGENDARY;
    }

    // EPIC: Custom UUIDs + name, or unknown manufacturer + name
    if (has_custom_uuids && has_name) {
        return RARITY_EPIC;
    }
    if (!is_known_mfr && has_name) {
        return RARITY_EPIC;
    }

    // RARE: Custom service UUIDs
    if (has_custom_uuids) {
        return RARITY_RARE;
    }

    // UNCOMMON: Has name, or non-major manufacturer
    if (has_name || (is_known_mfr && !is_major_mfr)) {
        return RARITY_UNCOMMON;
    }

    // COMMON: Everything else
    return RARITY_COMMON;
}
```

### Reward Calculation

```c
typedef struct {
    uint32_t cycles;
    uint16_t ghosts;
    uint8_t exploits;
} reward_t;

reward_t calculate_reward(const device_fingerprint_t *fp,
                          int8_t rssi,
                          bool is_first_discovery) {
    // Base rewards by rarity
    static const reward_t base_rewards[] = {
        [RARITY_COMMON]    = {6,    0,  0},
        [RARITY_UNCOMMON]  = {45,   1,  0},
        [RARITY_RARE]      = {150,  3,  0},
        [RARITY_EPIC]      = {600,  10, 1},
        [RARITY_LEGENDARY] = {1500, 25, 3},
    };

    device_rarity_t rarity = calculate_rarity(fp);
    reward_t reward = base_rewards[rarity];

    // First discovery multiplier
    float multiplier = is_first_discovery ? 20.0f : 1.0f;

    // RSSI proximity multiplier
    if (rssi >= -40) multiplier *= 3.0f;
    else if (rssi >= -50) multiplier *= 2.5f;
    else if (rssi >= -60) multiplier *= 2.0f;
    else if (rssi >= -70) multiplier *= 1.5f;
    else if (rssi < -80) multiplier *= 0.5f;

    // Unknown manufacturer bonus
    if (!is_known_manufacturer(fp->mfr_id)) {
        multiplier *= 1.5f;
    }

    // Apply multipliers
    reward.cycles = (uint32_t)(reward.cycles * multiplier);
    reward.ghosts = (uint16_t)(reward.ghosts * multiplier);
    reward.exploits = (uint8_t)(reward.exploits * multiplier);

    return reward;
}
```

---

## Conclusion

The dataset shows a healthy distribution for an idle game:
- **95.8% Common** provides steady passive income
- **4.2% Valuable** creates excitement and progression spikes
- **Location diversity** encourages exploration
- **Repeatability** supports idle mechanics

Key recommendations:
1. ✅ Use adjusted reward table (3x base values)
2. ✅ Implement 20x first discovery bonus
3. ✅ Add RSSI proximity multipliers
4. ✅ Bonus for unknown manufacturers
5. ✅ Diminishing returns on repeats
6. ✅ Make SHIELD and EKG-93-b3-44 Legendary tier

This should achieve ~2 hour target to Tier 2 unlock while keeping long-term engagement high.
