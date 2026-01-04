# BLE RSSI Analysis Summary

Analysis of `ble_log.csv` - **51,067 BLE advertisement records** collected over ~68 minutes

## 1. Overall RSSI Distribution

- **Total Samples**: 51,067
- **Min RSSI**: -104 dBm (extremely weak signal)
- **Max RSSI**: -34 dBm (extremely strong signal - within centimeters)
- **Mean RSSI**: -79.48 dBm
- **Median RSSI**: -83 dBm
- **Standard Deviation**: 12.84 dBm

### Distribution Pattern

The distribution shows a clear peak at -90 dBm (24.8% of readings), with 59.5% of signals falling in the "far" range (-80 to -95 dBm). Only 23% of readings show strong signals (> -70 dBm), indicating most detected devices are from neighboring apartments.

```
  -105 dBm |     2 (  0.0%)
  -100 dBm | ██████ 1347 (  2.6%)
   -95 dBm | ██████████████████████████████████████████ 8979 ( 17.6%)
   -90 dBm | ████████████████████████████████████████████████████████████ 12653 ( 24.8%) ← Peak
   -85 dBm | █████████████████████████████ 6319 ( 12.4%)
   -80 dBm | ████████████████████████ 5142 ( 10.1%)
   -75 dBm | ███████████████████ 4184 (  8.2%)
   -70 dBm | ████████████████ 3435 (  6.7%)
   -65 dBm | ███████████████ 3338 (  6.5%)
   -60 dBm | █████████████████ 3779 (  7.4%)
   -55 dBm | ███  748 (  1.5%)
   -50 dBm | █  349 (  0.7%)
   -45 dBm | ██  470 (  0.9%)
   -40 dBm |   132 (  0.3%)
   -35 dBm |   190 (  0.4%)
```

## 2. Proximity Breakdown

| Category | RSSI Range | Samples | Percentage | Interpretation |
|----------|------------|---------|------------|----------------|
| Very Close | > -60 dBm | 4,906 | 9.6% | Within 3 meters - your devices |
| Close | -60 to -70 dBm | 6,832 | 13.4% | Same room (3-5m) |
| Medium | -70 to -80 dBm | 8,940 | 17.5% | Nearby rooms (5-10m) |
| Far | -80 to -90 dBm | 17,421 | 34.1% | Different floors/apartments |
| Very Far | < -90 dBm | 12,968 | 25.4% | Neighbors' devices |

**Key Insight**: 59.5% of all signals are from far/very far devices - **the majority of BLE traffic is noise from neighbors**, not your own devices.

## 3. RSSI by Manufacturer

### Apple (0x004C) - 33,648 samples (65.9%)

- **Mean**: -77.61 dBm
- **Median**: -84 dBm
- **Range**: -104 to -34 dBm (70 dBm spread!)
- **Std Dev**: 14.69 dBm (HIGHEST variability)
- **Analysis**: Apple dominates the airwaves. The extreme variability (14.7 dBm std dev) comes from:
  - MAC address randomization (same device looks like many)
  - Wide range of device types (iPhones, AirPods, Macs, HomePods)
  - Variable transmission power

### Unknown (0x0000) - 8,803 samples (17.2%)

- **Mean**: -81.76 dBm
- **Median**: -82 dBm
- **Range**: -100 to -68 dBm
- **Std Dev**: 6.60 dBm
- **Analysis**: Generic/unidentified beacons. Consistent signal patterns.

### Samsung (0x0075) - 4,924 samples (9.6%)

- **Mean**: -84.87 dBm
- **Median**: -86 dBm
- **Range**: -99 to -63 dBm
- **Std Dev**: 7.25 dBm (Very consistent)
- **Analysis**: Samsung devices show stable signals - mostly TVs and appliances. Excellent for proximity detection.

### Generic/Custom (0xFFFF) - 1,766 samples (3.5%)

- **Mean**: -87.51 dBm
- **Median**: -87 dBm
- **Range**: -99 to -76 dBm
- **Std Dev**: 4.17 dBm
- **Analysis**: Custom devices with non-standard manufacturer IDs. Very stable.

### Google/Alphabet (0x06E0) - 1,712 samples (3.4%)

- **Mean**: -79.32 dBm
- **Median**: -79 dBm
- **Range**: -99 to -71 dBm
- **Std Dev**: 3.98 dBm (MOST stable)
- **Analysis**: Single PLWF106 device (smart plug). Extremely consistent - ideal for location anchoring.

### Microsoft (0x0006) - 27 samples (0.05%)

- **Mean**: -95.81 dBm
- **Median**: -96 dBm
- **Range**: -101 to -93 dBm
- **Std Dev**: 1.71 dBm
- **Analysis**: Distant device, very weak but consistent signal.

## 4. Unique Device Counts

| Metric | Count |
|--------|-------|
| Unique MAC addresses | 323 |
| Unique fingerprint hashes | 472 |
| Named devices | 8 |
| Samples with device names | 11,355 (22.2%) |

The 472 unique fingerprints from 323 MACs shows the effect of MAC randomization - the same physical device can generate multiple fingerprints as its MAC rotates.

## 5. Top Named Devices

| Device Name | Samples | Mean RSSI | Best RSSI | Std Dev | Type |
|-------------|---------|-----------|-----------|---------|------|
| EKG-93-b3-44 | 4,570 | -78.2 dBm | -68 dBm | 4.7 dBm | Medical/Fitness |
| FELLOW518F | 2,332 | -88.5 dBm | -81 dBm | 3.7 dBm | Smart kettle |
| PLWF106 | 1,712 | -79.3 dBm | -71 dBm | 4.0 dBm | Google smart plug |
| 77" OLED | 1,050 | -74.8 dBm | -63 dBm | 5.1 dBm | Samsung TV |
| Snooz-1B20 | 801 | -89.7 dBm | -84 dBm | 3.2 dBm | White noise machine |
| SHIELD | 640 | -85.2 dBm | -76 dBm | 3.9 dBm | NVIDIA Shield |
| 75" Neo QLED | 246 | -86.0 dBm | -81 dBm | 3.5 dBm | Samsung TV |
| Ember Ceramic Mug | 4 | -95.8 dBm | -95 dBm | 1.0 dBm | Smart mug |

### Most Variable (Likely Mobile or Multi-path)

1. **77" OLED** - Std Dev: 5.1 dBm (large screen = multi-path reflections)
2. **EKG-93-b3-44** - Std Dev: 4.7 dBm (possibly worn/moved)
3. **PLWF106** - Std Dev: 4.0 dBm

### Most Stable (Stationary Beacons)

1. **Snooz-1B20** - Std Dev: 3.2 dBm
2. **75" Neo QLED** - Std Dev: 3.5 dBm
3. **FELLOW518F** - Std Dev: 3.7 dBm

## 6. Strongest Signals Detected

| Device | Best RSSI | Mean RSSI | Interpretation |
|--------|-----------|-----------|----------------|
| 77" OLED | -63 dBm | -74.8 dBm | Same room, large TV |
| EKG-93-b3-44 | -68 dBm | -78.2 dBm | Nearby health device |
| PLWF106 | -71 dBm | -79.3 dBm | Smart plug in same room |
| SHIELD | -76 dBm | -85.2 dBm | Gaming device nearby |
| 75" Neo QLED | -81 dBm | -86.0 dBm | TV in different room |
| FELLOW518F | -81 dBm | -88.5 dBm | Kitchen (different room) |
| Snooz-1B20 | -84 dBm | -89.7 dBm | Bedroom? |
| Ember Ceramic Mug | -95 dBm | -95.8 dBm | Far away, rarely on |

## 7. Recommendations for Signal Farmer

### Proximity Thresholds (Implemented)

Based on this data, the game uses three tiers:

| Tier | RSSI Range | Multiplier | % of Traffic |
|------|------------|------------|--------------|
| Close | ≥ -60 dBm | 2.0x | 9.6% |
| Medium | -60 to -80 dBm | 1.5x | 30.9% |
| Far | < -80 dBm | 1.0x | 59.5% |

*See: `components/signal_farmer/sf_rewards.c:19` - `get_rssi_multiplier()`*

### Filtering Strategy

1. **Apple devices**: High variability makes them unreliable for distance estimation, but they're the majority of traffic. Treat as "common" signals.

2. **Samsung/Google devices**: Stable signals, good for proximity detection. Higher rarity tier.

3. **Named devices**: Only 22% have names, making named devices inherently rarer and more interesting.

4. **Weak signals (< -90 dBm)**: 25% of traffic is very weak - likely neighbors. These are "noise" but still count for base Cycles.

### Game Balance Implications

- **~750 advertisements/minute** at peak
- **~66% Apple** (common, high variability)
- **~10% Samsung** (uncommon, stable)
- **~3% custom UUIDs** (rare)
- **~22% with names** (more interesting for display)

## 8. Key Insights

1. **Most signals are noise**: 59.5% of traffic is from far/very far devices (neighbors' apartments)

2. **Apple dominates**: 66% of all advertisements are from Apple devices

3. **Your devices stand out**: Close devices (>-60 dBm) are only 9.6% of traffic but clearly distinguishable

4. **Named devices are rare**: Only 8 unique named devices out of 472 fingerprints (1.7%)

5. **Signal stability varies by type**: Google is most stable (3.98 dBm std dev), Apple is least stable (14.69 dBm)

6. **The -90 dBm peak**: Nearly 25% of all signals cluster at -90 dBm - this is the "background radiation" from the neighborhood

## Analysis Files

- `analyze_rssi.py` - Complete RSSI analysis script
- `rssi_histogram.py` - Distribution visualization (generates the histogram above)
- `interesting_devices.py` - Device categorization for gaming

Run `uv run rssi_histogram.py` to regenerate the histogram at any time.
