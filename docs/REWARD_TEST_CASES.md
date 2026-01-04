# Resource/Rarity System - Test Cases

**Real-world test cases derived from actual BLE log data (25,150 advertisements)**

Use these to verify your implementation matches expected behavior.

---

## Test Case 1: Common Apple Device (Baseline)

**Input**:
```c
manufacturer_id = 0x004C
manufacturer_data = "1006081DB9AAF008" (Nearby Info, type 0x10)
device_name = ""
service_uuids = []
rssi = -90
is_first_catch = true
```

**Expected Rarity Calculation**:
- Manufacturer score: 0 (Apple common)
- Service score: 0 (no services)
- Data richness: 5 (has mfr data)
- Confidence bonus: 15 (assume 70%)
- **Total: 20 → Rarity 2 (★★☆☆☆ Uncommon)**

**Expected Rewards**:
- Base (★★☆☆☆): 25 Signal, 10 Fragments, 0 Essence
- RSSI (-90): ×1.0
- No bonuses active
- **Final: 25 Signal, 10 Fragments, 0 Essence**

**Test Assertions**:
```c
assert(rarity == 2);
assert(reward.signal == 25);
assert(reward.data_fragments == 10);
assert(reward.essence == 0);
assert(reward.is_artifact == false);
```

---

## Test Case 2: FELLOW518F Smart Mug

**Input**:
```c
manufacturer_id = 0x0000
manufacturer_data = ""
device_name = "FELLOW518F"
service_uuids = [0x1820]  // IPv6 over BLE
rssi = -65
is_first_catch = true
```

**Expected Rarity Calculation**:
- Manufacturer score: 60 (unknown)
  - Has name: -30 (known product)
  - Has service: -10 (not custom)
  - Final: 20
- Service score: 15 (IPv6 service)
- Data richness: 5 (name present)
- Confidence bonus: 15 (assume 75%)
- **Total: 55 → Rarity 3 (★★★☆☆ Rare)**

**Expected Rewards**:
- Base (★★★☆☆): 50 Signal, 20 Fragments, 1 Essence
- RSSI (-65): ×1.5
- **Subtotal: 75 Signal, 30 Fragments, 1 Essence**
- Artifact: "IPv6 Pioneer" unlocked
- **Final: 75 Signal, 30 Fragments, 1 Essence + Artifact**

**Test Assertions**:
```c
assert(rarity == 3);
assert(reward.signal == 75);
assert(reward.data_fragments == 30);
assert(reward.essence == 1);
assert(reward.is_artifact == true);
assert(strcmp(reward.artifact_name, "IPv6 Pioneer") == 0);
```

---

## Test Case 3: Ember Ceramic Mug

**Input**:
```c
manufacturer_id = 0x03C1
manufacturer_data = "..." (has data)
device_name = "Ember Ceramic Mug"
service_uuids = [0x180A]  // Device Information
rssi = -58
is_first_catch = true
```

**Expected Rarity Calculation**:
- Manufacturer score: 10 (niche brand)
- Service score: 10 (Device Info)
- Data richness: 10 (name + service + mfr data)
- Confidence bonus: 20 (assume 80%)
- **Total: 50 → Rarity 3 (★★★☆☆ Rare)**

**Expected Rewards**:
- Base (★★★☆☆): 50 Signal, 20 Fragments, 1 Essence
- RSSI (-58): ×2.0
- **Final: 100 Signal, 40 Fragments, 2 Essence**

**Test Assertions**:
```c
assert(rarity == 3);
assert(reward.signal == 100);
assert(reward.data_fragments == 40);
assert(reward.essence == 2);
```

---

## Test Case 4: SHIELD Device (Legendary Find)

**Input**:
```c
manufacturer_id = 0xFFFF
manufacturer_data = "..."
device_name = "SHIELD"
service_uuids = [0x3456]  // Custom proprietary UUID
rssi = -83
is_first_catch = true
```

**Expected Rarity Calculation**:
- Manufacturer score: 80 (0xFFFF = invalid/suspicious)
- Service score: 50 (0x3456 = completely custom)
- Data richness: 10 (name + service)
- Confidence bonus: 20 (assume 90%)
- **Total: 160 → Rarity 5 (★★★★★ Legendary)**

**Expected Rewards**:
- Base (★★★★★): 200 Signal, 80 Fragments, 10 Essence
- RSSI (-83): ×1.0
- **Subtotal: 200 Signal, 80 Fragments, 10 Essence**
- Custom UUID bonus: +50 Fragments
- Privacy device bonus (0xFFFF): +5 Essence
- First SHIELD bonus: +100 Signal, +50 Fragments
- Artifact: "SHIELD Prototype" unlocked
- **Final: 300 Signal, 180 Fragments, 15 Essence + Artifact**

**Test Assertions**:
```c
assert(rarity == 5);
assert(reward.signal == 300);
assert(reward.data_fragments == 180);
assert(reward.essence == 15);
assert(reward.is_artifact == true);
assert(strcmp(reward.artifact_name, "SHIELD Prototype") == 0);
```

---

## Test Case 5: Aranet4 CO₂ Sensor

**Input**:
```c
manufacturer_id = 0x0702
manufacturer_data = "..."
device_name = "Aranet4 24C22"
service_uuids = [0xFCE0]  // Proprietary sensor service
rssi = -72
is_first_catch = true
```

**Expected Rarity Calculation**:
- Manufacturer score: 15 (uncommon)
- Service score: 40 (proprietary 0xFC00-0xFDFF range)
- Data richness: 15 (full data)
- Confidence bonus: 20 (assume 85%)
- **Total: 90 → Rarity 5 (★★★★★ Legendary)**

**Expected Rewards**:
- Base (★★★★★): 200 Signal, 80 Fragments, 10 Essence
- RSSI (-72): ×1.2
- **Subtotal: 240 Signal, 96 Fragments, 12 Essence**
- Custom UUID bonus: +50 Fragments
- Artifact: "Environmental Oracle" unlocked
- **Final: 240 Signal, 146 Fragments, 12 Essence + Artifact**

**Test Assertions**:
```c
assert(rarity == 5);
assert(reward.signal == 240);
assert(reward.data_fragments == 146);
assert(reward.essence == 12);
assert(reward.is_artifact == true);
assert(strcmp(reward.artifact_name, "Environmental Oracle") == 0);
```

---

## Test Case 6: Re-Sighting iPhone

**Input**:
```c
manufacturer_id = 0x004C
rssi = -67
is_first_catch = false
creature_rarity = 2  // Uncommon
sightings_today = 15
```

**Expected Rewards**:
- Base: 1 Signal
- Proximity bonus (RSSI -67): +1 Signal (medium range)
- Rarity bonus: +0 (only for ≥3★)
- **Final: 2 Signal, 0 Fragments, 0 Essence**

**Test Assertions**:
```c
assert(reward.signal == 2);
assert(reward.data_fragments == 0);
assert(reward.essence == 0);
```

---

## Test Case 7: Re-Sighting SHIELD Device (Close)

**Input**:
```c
manufacturer_id = 0xFFFF
rssi = -48
is_first_catch = false
creature_rarity = 5  // Legendary
sightings_today = 3
```

**Expected Rewards**:
- Base: 1 Signal
- Proximity bonus (RSSI -48): +5 Signal, +1 Fragment (very close)
- Rarity bonus (5★): +5 Signal, +2 Fragments
- **Subtotal: 11 Signal, 3 Fragments**
- Artifact multiplier (assume SHIELD Prototype active): ×1.05
- **Final: 11 Signal, 3 Fragments, 0 Essence**

**Test Assertions**:
```c
assert(reward.signal == 11);
assert(reward.data_fragments == 3);
assert(reward.essence == 0);
```

---

## Test Case 8: Discovery Streak Bonus

**Input**:
```c
manufacturer_id = 0x0087  // Garmin
device_name = "Garmin Venu 2"
service_uuids = [0x180D]  // Heart Rate
rssi = -60
is_first_catch = true
current_streak = 5  // 5 new devices in last 10 minutes
```

**Expected Rarity Calculation**:
- Manufacturer score: 20 (Garmin = rare)
- Service score: 10 (Heart Rate)
- Data richness: 5 (name)
- Confidence bonus: 20
- **Total: 55 → Rarity 3 (★★★☆☆ Rare)**

**Expected Rewards**:
- Base (★★★☆☆): 50 Signal, 20 Fragments, 1 Essence
- RSSI (-60): ×2.0
- **Subtotal: 100 Signal, 40 Fragments, 2 Essence**
- Streak bonus (5 in 10 min = Hot Streak): ×2.0 Signal, ×1.5 Fragments
- **Final: 200 Signal, 60 Fragments, 2 Essence**

**Test Assertions**:
```c
assert(rarity == 3);
assert(reward.signal == 200);
assert(reward.data_fragments == 60);
assert(reward.essence == 2);
```

---

## Test Case 9: Diversity Multiplier Active

**Input**:
```c
manufacturer_id = 0x0310  // Fitbit
device_name = "Fitbit Charge 5"
service_uuids = [0x180F]  // Battery
rssi = -70
is_first_catch = true

// Player diversity stats:
manufacturer_count = 15
service_uuid_count = 20
device_type_count = 8
has_all_rarities = true
```

**Expected Diversity Multiplier**:
- Manufacturers: (15/5) × 5% = 15%
- Services: (20/10) × 3% = 6%
- Device types: 8 × 2% = 16%
- All rarities: 10%
- **Total: 1.47x**

**Expected Rarity**:
- Manufacturer score: 20 (Fitbit)
- Service score: 0 (Battery is common)
- Data richness: 5
- Confidence bonus: 20
- **Total: 45 → Rarity 3 (★★★☆☆ Rare)**

**Expected Rewards**:
- Base (★★★☆☆): 50 Signal, 20 Fragments, 1 Essence
- RSSI (-70): ×1.5
- **Subtotal: 75 Signal, 30 Fragments, 1 Essence**
- Diversity multiplier: ×1.47
- **Final: 110 Signal, 44 Fragments, 1 Essence**

**Test Assertions**:
```c
assert(rarity == 3);
assert(reward.signal >= 109 && reward.signal <= 111);  // Allow rounding
assert(reward.data_fragments >= 43 && reward.data_fragments <= 45);
assert(reward.essence == 1);
```

---

## Test Case 10: Full Multiplier Stack (Jackpot Scenario)

**Input**:
```c
// Hypothetical medical device
manufacturer_id = 0x0123
device_name = "Dexcom G6"
service_uuids = [0x1808, 0x180F, 0xABCD]  // Glucose + Battery + Custom
rssi = -55

is_first_catch = true
current_streak = 10  // Frenzy!
diversity = {mfr: 20, svc: 30, types: 12, all_rarities: true}
artifacts_active = {SHIELD: 1.05, IPv6: 1.08, Medical: 1.15}
```

**Expected Diversity Multiplier**:
- (20/5)×5% + (30/10)×3% + 12×2% + 10% = 63%
- **Total: 1.63x**

**Expected Artifact Multiplier**:
- 1.05 + 0.08 + 0.15 = 1.28x
- **Total: 1.28x**

**Expected Rarity**:
- Manufacturer: 50 (medical device)
- Services: 20 (Glucose) + 40 (custom 0xABCD) = 60
- Data richness: 20 (multiple services, full data)
- Confidence: 20 (assume 95%)
- **Total: 150 → Rarity 5 (★★★★★ Legendary)**

**Expected Rewards**:
```
Base (★★★★★): 200 Signal, 80 Fragments, 10 Essence

× RSSI (-55, Very Close): ×2.5
    500 Signal, 200 Fragments, 25 Essence

× Diversity (1.63x):
    815 Signal, 326 Fragments, 40 Essence

× Streak (Frenzy, ×3.0 Signal, ×2.0 Fragments):
    2,445 Signal, 652 Fragments, 40 Essence

× Artifacts (1.28x):
    3,130 Signal, 835 Fragments, 51 Essence

+ Special bonuses:
    Medical device: +300 Signal, +100 Fragments, +10 Essence
    Custom UUID: +50 Fragments
    First rare medical: +50 Signal, +20 Fragments, +2 Essence

FINAL: 3,480 Signal, 1,005 Fragments, 63 Essence
+ Medical Monitor Artifact
```

**Test Assertions**:
```c
assert(rarity == 5);
assert(reward.signal >= 3400 && reward.signal <= 3500);
assert(reward.data_fragments >= 980 && reward.data_fragments <= 1020);
assert(reward.essence >= 60 && reward.essence <= 65);
assert(reward.is_artifact == true);
```

**Expected UI**:
```
╔═══════════════════════════════╗
║   JACKPOT! LEGENDARY FIND!    ║
╚═══════════════════════════════╝

  Dexcom G6
  ★★★★★ LEGENDARY

  INCREDIBLE REWARDS:
  🔋 +3,480 Signal
  📊 +1,005 Data Fragments
  ✨ +63 Essence

  🏆 ARTIFACT UNLOCKED!
  "Medical Monitor"
  → +15% from health devices FOREVER!

  BONUSES ACTIVE:
  • Proximity: +150% (very close!)
  • Diversity: +63% (amazing collection!)
  • Streak: FRENZY! +200%
  • Artifacts: +28%
  • Medical device bonus: +300 Signal!

  This is a once-in-a-lifetime find!
```

---

## Test Case 11: Daily Sighting Cap

**Input**:
```c
manufacturer_id = 0x004C
rssi = -50
is_first_catch = false
creature_rarity = 2
sightings_today = 105  // Over cap
```

**Expected Rewards**:
- Base: 1 Signal
- Proximity bonus: +5 Signal (very close)
- **Subtotal: 6 Signal**
- Daily cap (≥100): Reduce to 0
- **Final: 0 Signal, 0 Fragments, 0 Essence**

**Test Assertions**:
```c
assert(reward.signal == 0);
assert(reward.data_fragments == 0);
assert(reward.essence == 0);
```

**Expected UI**:
```
Device seen too many times today!
(Daily limit: 100 sightings per device)

Come back tomorrow for more rewards.
```

---

## Test Case 12: Unknown Device With Custom UUID

**Input**:
```c
manufacturer_id = 0x0000
manufacturer_data = ""
device_name = ""
service_uuids = [0x1234]  // Completely custom, <0x1800
rssi = -75
is_first_catch = true
```

**Expected Rarity Calculation**:
- Manufacturer score: 60 (unknown)
  - Has custom UUID: +20
  - No name: +0
  - Final: 80
- Service score: 50 (custom UUID <0x1800)
- Data richness: 5 (has service)
- Confidence bonus: 15
- **Total: 150 → Rarity 5 (★★★★★ Legendary)**

**Expected Rewards**:
- Base (★★★★★): 200 Signal, 80 Fragments, 10 Essence
- RSSI (-75): ×1.2
- **Subtotal: 240 Signal, 96 Fragments, 12 Essence**
- Custom UUID bonus: +50 Fragments
- Artifact: "Unknown Entity" unlocked
- **Final: 240 Signal, 146 Fragments, 12 Essence + Artifact**

**Test Assertions**:
```c
assert(rarity == 5);
assert(reward.signal == 240);
assert(reward.data_fragments == 146);
assert(reward.essence == 12);
assert(reward.is_artifact == true);
assert(strcmp(reward.artifact_name, "Unknown Entity") == 0);
```

---

## Test Case 13: Artifact Multiplier Stacking

**Input**:
```c
manufacturer_id = 0x0075  // Samsung
device_name = "Galaxy Watch4"
service_uuids = [0x180F]
rssi = -62
is_first_catch = true

// Artifacts already unlocked:
// - SHIELD Prototype: +5% Signal
// - IPv6 Pioneer: +8% Signal (IoT)
// - The Collector: +10% all
```

**Expected Artifact Multiplier**:
- Samsung = not affected by SHIELD/IPv6
- The Collector = +10% all
- **Total: 1.10x**

**Expected Rarity**:
- Manufacturer: 0 (Samsung common)
- Service: 0 (Battery)
- Data richness: 5 (name)
- Confidence: 15
- **Total: 20 → Rarity 2 (★★☆☆☆ Uncommon)**

**Expected Rewards**:
- Base (★★☆☆☆): 25 Signal, 10 Fragments, 0 Essence
- RSSI (-62): ×2.0
- **Subtotal: 50 Signal, 20 Fragments**
- Artifact (1.10x):
- **Final: 55 Signal, 22 Fragments, 0 Essence**

**Test Assertions**:
```c
assert(rarity == 2);
assert(reward.signal == 55);
assert(reward.data_fragments == 22);
assert(reward.essence == 0);
```

---

## Test Case 14: Apple AirPods (Rare Apple Type)

**Input**:
```c
manufacturer_id = 0x004C
manufacturer_data = "07..." // Type byte 0x07 (AirPods)
device_name = "AirPods Pro"
service_uuids = []
rssi = -58
is_first_catch = true
```

**Expected Rarity Calculation**:
- Manufacturer: 0 (Apple)
- Apple type bonus: +15 (AirPods are rare type)
- Service: 0
- Data richness: 10 (name + special mfr data)
- Confidence: 20
- **Total: 45 → Rarity 3 (★★★☆☆ Rare)**

**Expected Rewards**:
- Base (★★★☆☆): 50 Signal, 20 Fragments, 1 Essence
- RSSI (-58): ×2.0
- **Subtotal: 100 Signal, 40 Fragments, 2 Essence**
- Apple AirPods bonus: +25 Signal
- **Final: 125 Signal, 40 Fragments, 2 Essence**
- Achievement: "Audio Collector" progress

**Test Assertions**:
```c
assert(rarity == 3);
assert(reward.signal == 125);
assert(reward.data_fragments == 40);
assert(reward.essence == 2);
```

---

## Test Case 15: PLWF106 (High Advertisement Rate)

**Input**:
```c
manufacturer_id = 0x06E0
manufacturer_data = "..."
device_name = "PLWF106"
service_uuids = [0xFFEE]  // Proprietary
rssi = -78

is_first_catch = false  // Already seen
sightings_today = 45  // Not capped yet
sightings_total = 1899  // Very high (from dataset)
```

**Expected Rewards (Re-sighting)**:
- Base: 1 Signal
- Proximity: +0 (RSSI -78 = far)
- Rarity bonus: +2 (assume Rare 3★)
- **Final: 3 Signal, 1 Fragment, 0 Essence**

**Test Assertions**:
```c
assert(reward.signal == 3);
assert(reward.data_fragments == 1);
assert(reward.essence == 0);
```

**Note**: High sighting count doesn't reduce rewards until daily cap (100).

---

## Batch Test Runner

```c
typedef struct {
    const char *name;
    // Inputs
    uint16_t mfr_id;
    const char *mfr_data;
    const char *device_name;
    uint16_t service_uuids[16];
    uint8_t service_count;
    int8_t rssi;
    bool is_first_catch;
    // Expected outputs
    uint8_t expected_rarity;
    uint16_t expected_signal;
    uint16_t expected_fragments;
    uint16_t expected_essence;
    bool expected_artifact;
} test_case_t;

const test_case_t TEST_CASES[] = {
    {
        .name = "Common iPhone",
        .mfr_id = 0x004C,
        .mfr_data = "1006081DB9AAF008",
        .device_name = "",
        .service_uuids = {},
        .service_count = 0,
        .rssi = -90,
        .is_first_catch = true,
        .expected_rarity = 2,
        .expected_signal = 25,
        .expected_fragments = 10,
        .expected_essence = 0,
        .expected_artifact = false
    },
    {
        .name = "SHIELD Legendary",
        .mfr_id = 0xFFFF,
        .device_name = "SHIELD",
        .service_uuids = {0x3456},
        .service_count = 1,
        .rssi = -83,
        .is_first_catch = true,
        .expected_rarity = 5,
        .expected_signal = 300,  // Including bonuses
        .expected_fragments = 180,
        .expected_essence = 15,
        .expected_artifact = true
    },
    // ... more test cases
};

void run_all_tests() {
    int passed = 0;
    int failed = 0;

    for (int i = 0; TEST_CASES[i].name != NULL; i++) {
        test_case_t *tc = &TEST_CASES[i];

        // Set up fingerprint
        fingerprint_features_t features = {0};
        features.manufacturer_id = tc->mfr_id;
        strcpy(features.device_name, tc->device_name);
        memcpy(features.service_uuids_16, tc->service_uuids,
               tc->service_count * sizeof(uint16_t));
        features.service_uuids_16_count = tc->service_count;

        // Calculate rarity
        uint8_t rarity = calculate_rarity(&features);

        // Calculate rewards
        scan_reward_t reward = calculate_complete_reward(
            &features, tc->rssi, tc->is_first_catch, ...);

        // Verify
        bool test_passed = true;
        test_passed &= (rarity == tc->expected_rarity);
        test_passed &= (reward.signal == tc->expected_signal);
        test_passed &= (reward.data_fragments == tc->expected_fragments);
        test_passed &= (reward.essence == tc->expected_essence);
        test_passed &= (reward.is_artifact == tc->expected_artifact);

        if (test_passed) {
            passed++;
            printf("✓ %s\n", tc->name);
        } else {
            failed++;
            printf("✗ %s\n", tc->name);
            printf("  Expected rarity %d, got %d\n",
                   tc->expected_rarity, rarity);
            printf("  Expected %d Signal, got %d\n",
                   tc->expected_signal, reward.signal);
        }
    }

    printf("\n%d/%d tests passed\n", passed, passed + failed);
}
```

---

## Performance Benchmarks

**Expected calculation times** (ESP32-S3 @ 240MHz):

| Operation | Target Time | Notes |
|-----------|-------------|-------|
| Parse advertisement | <100 µs | BLE data extraction |
| Calculate rarity | <50 µs | Score calculation |
| Calculate rewards | <100 µs | All multipliers |
| Check artifacts | <50 µs | Pattern matching |
| Update diversity | <200 µs | NVS lookup + update |
| Total per scan | <500 µs | Full pipeline |

**Memory usage**:

| Structure | Size | Count | Total |
|-----------|------|-------|-------|
| fingerprint_features_t | ~256 bytes | 1 | 256 B |
| scan_reward_t | ~48 bytes | 1 | 48 B |
| diversity_stats_t | ~512 bytes | 1 | 512 B |
| discovery_streak_t | ~88 bytes | 1 | 88 B |
| **Total stack** | | | **~1 KB** |

---

## Integration Test

**Full end-to-end test** (simulates real scanning session):

```c
void test_full_session() {
    // Simulate 15-minute mall walk
    // Expected: 15-30 new devices, 500-1200 Signal

    uint32_t total_signal = 0;
    uint32_t total_fragments = 0;
    uint32_t total_essence = 0;
    uint32_t new_devices = 0;

    // Simulate device encounters
    const char *devices[] = {
        "iPhone 1", "iPhone 2", "Samsung 1", "SHIELD 1",
        "Fitbit 1", "AirPods", "FELLOW518F", "Ember Mug",
        "Galaxy Watch", "SHIELD 2", // ... more devices
    };

    for (int i = 0; i < 20; i++) {
        // Simulate scan
        scan_reward_t reward = simulate_device_scan(devices[i]);

        total_signal += reward.signal;
        total_fragments += reward.data_fragments;
        total_essence += reward.essence;

        if (reward.is_first_catch) {
            new_devices++;
        }
    }

    // Verify totals are in expected range
    assert(new_devices >= 10 && new_devices <= 20);
    assert(total_signal >= 400 && total_signal <= 1500);
    assert(total_fragments >= 50 && total_fragments <= 300);
    assert(total_essence >= 0 && total_essence <= 15);

    printf("Session complete:\n");
    printf("  New devices: %d\n", new_devices);
    printf("  Total Signal: %d\n", total_signal);
    printf("  Total Fragments: %d\n", total_fragments);
    printf("  Total Essence: %d\n", total_essence);
}
```

---

**End of Test Cases**

Run these tests to verify your reward system implementation matches the design specifications!
