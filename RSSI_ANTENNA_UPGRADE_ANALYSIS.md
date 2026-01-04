# RSSI Distribution Analysis & Antenna Upgrade Thresholds

**Analysis Date:** December 26, 2025
**Dataset:** 51,067 BLE signals from real-world capture
**Purpose:** Define RSSI thresholds for Signal Farmer antenna upgrade progression

---

## Executive Summary

Analysis of 51,067 real BLE signals reveals a heavily skewed distribution toward weaker signals, with **79.78% of all signals at -90 dBm or weaker**. This creates excellent progression opportunities for the antenna upgrade system.

**Key Finding:** The median signal strength is **-83 dBm**, meaning half of all signals are weaker than this. Players will need to upgrade significantly to capture most signals.

---

## RSSI Distribution Histogram

| Range (dBm) | Count | Percentage | Visualization |
|-------------|-------|------------|---------------|
| -40 to -50  | 819 | 1.60% | ▓ |
| -50 to -60  | 4,527 | 8.86% | ▓▓▓▓ |
| -60 to -70  | 6,773 | 13.26% | ▓▓▓▓▓▓ |
| -70 to -80  | 9,326 | 18.26% | ▓▓▓▓▓▓▓▓▓ |
| -80 to -90  | 18,972 | **37.15%** | ▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓ |
| -90 to -100 | 10,326 | 20.22% | ▓▓▓▓▓▓▓▓▓▓ |
| -100 to -110 | 2 | <0.01% | |

**Distribution Shape:** Right-skewed with peak at -80 to -90 dBm range. Most signals are weak to very weak.

---

## Cumulative Signal Visibility

This shows what percentage of signals a player can detect at each RSSI threshold:

| Minimum RSSI | Signals Visible | Cumulative % |
|--------------|----------------|--------------|
| ≥ -40 dBm | 322 | **0.63%** |
| ≥ -50 dBm | 1,141 | **2.23%** |
| ≥ -60 dBm | 5,668 | **11.10%** |
| ≥ -70 dBm | 12,441 | **24.36%** |
| ≥ -80 dBm | 21,767 | **42.62%** |
| ≥ -90 dBm | 40,739 | **79.78%** |
| ≥ -100 dBm | 51,065 | **100.00%** |

**Progression Sweet Spot:** -60 dBm to -92 dBm provides steady 11% → 90% visibility growth.

---

## Recommended Antenna Upgrade Thresholds (8 Levels)

**Design Goal:** Players start seeing 10-15% of signals (close proximity only), progressing to 85-90% (nearly everything).

| Tier | Upgrade Name | RSSI Threshold | Visibility % | Range Description | Progression |
|------|-------------|----------------|--------------|-------------------|-------------|
| **Squat** | Coat Hanger Dipole | ≥ -60 dBm | **11.10%** | Very close only | Starting point |
| **Node** | Pringles Cantenna | ≥ -65 dBm | **17.64%** | Close proximity | +6.5% |
| **Subnet** | Yagi Array | ≥ -70 dBm | **24.36%** | Room-scale | +6.7% |
| **Mesh** | Helical Coil | ≥ -75 dBm | **32.56%** | Building-scale | +8.2% |
| **Grid** | Coffee Can Waveguide | ≥ -80 dBm | **42.62%** | Block-scale | +10.1% |
| **Nexus** | Parabolic Dish | ≥ -85 dBm | **55.00%** | District-scale | +12.4% |
| **Lattice** | Phased Array | ≥ -88 dBm | **68.83%** | City-scale | +13.8% |
| **Omninet** | Full Spectrum Net | ≥ -92 dBm | **89.59%** | Regional-scale | +20.8% |

### Progression Notes

- **Early game (Squat → Subnet):** Steady ~7% increases feel meaningful
- **Mid game (Mesh → Nexus):** Accelerating gains (8-12%) reward investment
- **Late game (Lattice → Omninet):** Final 20% jump is very satisfying
- **Total progression:** 11% → 90% gives 8x signal capture improvement

---

## Proximity Multiplier Impact

From the Signal Farmer design, proximity provides resource multipliers:

| Signal Strength | Count | % of Total | Multiplier | Impact |
|-----------------|-------|------------|------------|--------|
| ≥ -40 dBm (Very close) | 322 | 0.63% | **3.0x** | Rare but rewarding |
| -50 to -40 dBm (Close) | 819 | 1.60% | **2.5x** | Noticeable bonus |
| -60 to -50 dBm (Nearby) | 4,527 | 8.86% | **2.0x** | Common in early tiers |
| < -60 dBm (Normal/Far) | 45,399 | 88.91% | **1.0x** | Baseline |

**Key Insight:** Only ~11% of signals qualify for proximity multipliers. This makes getting physically close to devices a meaningful optimization strategy.

---

## Summary Statistics

| Metric | Value |
|--------|-------|
| **Total signals analyzed** | 51,067 |
| **Strongest signal** | -34 dBm |
| **Weakest signal** | -104 dBm |
| **Average signal** | -79.5 dBm |
| **Median signal** | -83 dBm |
| **Range span** | 70 dBm |

---

## Implementation Recommendations

### 1. Code Integration

Add RSSI filtering to the BLE scanner based on current antenna upgrade level:

```c
// In signal_farmer component
typedef enum {
    ANTENNA_COAT_HANGER = 0,  // -60 dBm threshold
    ANTENNA_PRINGLES,         // -65 dBm
    ANTENNA_YAGI,             // -70 dBm
    ANTENNA_HELICAL,          // -75 dBm
    ANTENNA_COFFEE_CAN,       // -80 dBm
    ANTENNA_PARABOLIC,        // -85 dBm
    ANTENNA_PHASED_ARRAY,     // -88 dBm
    ANTENNA_FULL_SPECTRUM,    // -92 dBm
} antenna_level_t;

const int8_t ANTENNA_THRESHOLDS[] = {
    -60, -65, -70, -75, -80, -85, -88, -92
};

bool signal_is_detectable(int8_t rssi, antenna_level_t level) {
    return rssi >= ANTENNA_THRESHOLDS[level];
}
```

### 2. Visual Feedback

Show players what they're missing:

- **Faint pulse animation** for signals just below threshold (-5 dBm buffer)
- **"Weak signal detected... upgrade antenna to capture!"** message
- **Counter showing missed signals** to motivate upgrades

### 3. Balancing Upgrade Costs

Based on visibility gains, costs should accelerate:

| Tier | Visibility Gain | Suggested Cost Multiplier |
|------|----------------|---------------------------|
| Squat → Node | +6.5% | 1x (base) |
| Node → Subnet | +6.7% | 2x |
| Subnet → Mesh | +8.2% | 5x |
| Mesh → Grid | +10.1% | 10x |
| Grid → Nexus | +12.4% | 25x |
| Nexus → Lattice | +13.8% | 50x |
| Lattice → Omninet | +20.8% | 100x (final upgrade) |

### 4. Testing Scenarios

Test with real-world environments:

- **Home/office:** Most signals -70 to -85 dBm (needs Grid tier)
- **Coffee shop:** Dense signals -60 to -80 dBm (needs Mesh tier)
- **Walking outdoors:** Sparse strong signals -50 to -70 dBm (needs Subnet tier)
- **Busy mall:** All ranges, weak signals dominate (benefits from Omninet)

---

## Expected Player Experience

### Early Game (Squat, 11% visibility)
**"I can only see devices right next to me."**
- Players see nearby phones, watches when very close
- Frustration builds motivation to upgrade
- RSSI multipliers are frequent (in proximity range)

### Mid Game (Mesh-Grid, 33-43% visibility)
**"I'm starting to see the whole room/building."**
- Comfortable scanning in home/office environments
- Starting to see background infrastructure (routers, IoT)
- Good balance of capture rate and progression hunger

### Late Game (Lattice-Omninet, 69-90% visibility)
**"I can see almost everything."**
- Capturing weak beacon spam, distant devices
- Completionist satisfaction
- Diminishing returns emphasize quality over quantity

---

## Conclusion

The recommended thresholds provide:
- ✅ **Smooth progression** from 11% to 90% visibility
- ✅ **Meaningful upgrades** with each tier adding 6-20% more signals
- ✅ **Real-world alignment** with typical BLE signal strengths
- ✅ **Gameplay variety** through proximity mechanics
- ✅ **Late-game satisfaction** with near-complete visibility

The heavily skewed RSSI distribution (79% at -90 dBm or weaker) naturally creates a rewarding upgrade path where early tiers feel limited but later tiers approach omniscience.
