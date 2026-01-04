# BLE Device Rarity Classification - Quick Reference

**Analysis Date:** 2025-12-26
**Dataset:** 51,067 advertisements, 472 unique devices
**Source:** ble_log.csv

---

## Rarity Distribution

```
★☆☆☆☆ Common       ████████████████████████████████████████ 452 (95.8%)
★★☆☆☆ Uncommon     ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░   8 ( 1.7%)
★★★☆☆ Rare         ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░   4 ( 0.8%)
★★★★☆ Epic         ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░   5 ( 1.1%)
★★★★★ Legendary    ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░   3 ( 0.6%)
```

---

## Classification Rules

### ★☆☆☆☆ Common (95.8%)
- Generic Apple/Samsung beacons
- No device name broadcast
- Standard manufacturer IDs (0x004C, 0x0075)
- No custom service UUIDs

**Examples:** Unnamed iPhones, unnamed Samsung phones

### ★★☆☆☆ Uncommon (1.7%)
- Devices with names from major manufacturers
- Known but non-major manufacturers (Microsoft, Google)

**Examples:** "77\" OLED" (Samsung TV), Microsoft Surface beacons

### ★★★☆☆ Rare (0.8%)
- Devices with custom service UUIDs (not standard 0x18xx or common vendor)
- Unknown manufacturers

**Examples:** Devices with UUID 0x3456, 0xFE07

### ★★★★☆ Epic (1.1%)
- Named devices + custom UUIDs
- Named devices from unknown manufacturers

**Examples:** FELLOW518F, PLWF106, Snooz-1B20, Ember Ceramic Mug

### ★★★★★ Legendary (0.6%)
- Medical/industrial devices (EKG, ECG in name)
- Named custom hardware with custom UUIDs (SHIELD)
- Unknown manufacturer + custom UUID + name

**Examples:** EKG-93-b3-44 (6,187 sightings!), SHIELD (custom UUID 0x3456)

---

## Recommended Rewards (Adjusted 3x from base)

| Rarity | Cycles (⟳) | Ghosts (Φ) | Exploits (⚠) |
|--------|-----------|-----------|--------------|
| ★☆☆☆☆ Common | 6 | 0 | 0 |
| ★★☆☆☆ Uncommon | 45 | 1 | 0 |
| ★★★☆☆ Rare | 150 | 3 | 0 |
| ★★★★☆ Epic | 600 | 10 | 1 |
| ★★★★★ Legendary | 1,500 | 25 | 3 |

### Multipliers

- **First discovery:** 20x all rewards
- **RSSI proximity:**
  - ≥ -40 dBm: 3.0x (RIGHT NEXT TO IT!)
  - -50 dBm: 2.5x (Very close)
  - -60 dBm: 2.0x (Close)
  - -70 dBm: 1.5x (Nearby)
  - -80 dBm: 1.0x (Normal)
  - < -80 dBm: 0.5x (Weak signal)
- **Unknown manufacturer:** +50%
- **Diversity bonus:** +10% per unique manufacturer (max +100%)
- **Streak bonus:** +100% if 5 new devices in 10 minutes

### Diminishing Returns

- 1st sighting: 20x (first discovery bonus)
- 2nd sighting: 1.0x (base rewards)
- 3rd sighting: 0.5x (half rewards)
- 4th+ sighting: 0.25x (floor, 25% of base)

---

## Example Reward Calculations

### Common iPhone (first discovery, -75 dBm)
```
6 ⟳ × 20 (first) × 1.0 (RSSI) = 120 ⟳
```

### Uncommon Samsung TV "77\" OLED" (first discovery, -60 dBm)
```
45 ⟳ × 20 (first) × 2.0 (RSSI close) = 1,800 ⟳
1 Φ × 20 × 2.0 = 40 Φ
```

### Legendary SHIELD (first discovery, -55 dBm, unknown mfr)
```
Base: 1,500 ⟳ × 20 (first) × 2.5 (RSSI) × 1.5 (unknown) = 112,500 ⟳
Ghosts: 25 Φ × 20 × 2.5 × 1.5 = 1,875 Φ
Exploits: 3 ⚠ × 20 × 2.5 × 1.5 = 225 ⚠
```

### Common iPhone (4th sighting, -75 dBm)
```
6 ⟳ × 0.25 (diminishing) × 1.0 (RSSI) = 1.5 ⟳ (floor)
```

---

## Expected Earnings

### First Hour (busy area, ~50 devices scanned)

Assumptions:
- 5 new discoveries (~4.8 Common, ~0.2 Uncommon/Rare/Epic/Legendary)
- 45 repeat sightings

**Total:** ~2,633 ⟳, ~34 Φ, ~3 ⚠ per hour

**Time to Tier 2 (10,000 ⟳):** ~3.8 hours

### Mid Game (hours 5-20)

Most Common devices already discovered. Earnings shift to:
- Occasional Uncommon/Rare finds
- Upgrades providing passive income
- Repeats at diminished rates

**Total:** ~150-200 ⟳/hour from scanning + upgrades

### Late Game (hours 20+)

- New discoveries extremely rare
- Heavy reliance on passive upgrades
- Location changes required for new finds
- Prestige becomes attractive

**Total:** Upgrades should provide 500+ ⟳/hour passive

---

## Notable Devices (Real Examples from Dataset)

| Device | Manufacturer | Sightings | Rarity | Notes |
|--------|-------------|-----------|--------|-------|
| EKG-93-b3-44 | Unknown | 6,187 | Legendary | Medical device, hospital location |
| SHIELD | Unknown | 398 (2 variants) | Legendary | Custom UUID 0x3456, perfect hacker find |
| FELLOW518F | Unknown | 2,332 | Epic | Smart home, very stationary |
| PLWF106 | Unknown | 1,712 | Epic | Unknown device type |
| 77" OLED | Samsung | 1,319 | Uncommon | TV, stationary |
| Snooz-1B20 | Unknown | 801 | Epic | Sleep sound machine |
| Ember Ceramic Mug | Unknown | 4 | Epic | Heated mug, genuinely rare |

---

## Key Insights for Game Design

1. **Apple Dominance (91.9%)**
   - Make Apple devices Common tier with low base rewards
   - This keeps volume high but individual value low
   - Non-Apple devices feel special even if technically "Common"

2. **Location-Based Gameplay**
   - Stationary devices (TV, smart home) = thousands of sightings
   - Medical devices = location-specific (hospital/clinic)
   - Mobile devices = more variable sighting counts
   - Encourages exploration of different areas

3. **Custom UUIDs = Exploits**
   - Only 2.5% of devices have custom UUIDs
   - This scarcity justifies Exploit (⚠) currency being valuable
   - Custom UUID devices should unlock special capabilities

4. **First Discovery Critical**
   - 20x multiplier makes first finds extremely valuable
   - Prevents "farming" single high-value device
   - Encourages finding new devices over grinding repeats

5. **Proximity Matters**
   - Strong RSSI bonus (up to 3x) rewards getting close
   - Makes "hunting" specific devices interesting
   - Adds skill element to idle game

---

## Implementation Checklist

- [ ] Implement rarity classification function (see RARITY_ANALYSIS_REPORT.md)
- [ ] Create reward calculation with all multipliers
- [ ] Track first discovery per device hash
- [ ] Track sighting count per device for diminishing returns
- [ ] Add RSSI proximity multiplier
- [ ] Add unknown manufacturer bonus
- [ ] Implement diversity bonus (unique manufacturer count)
- [ ] Implement streak bonus (5 new in 10 min)
- [ ] Add Legendary device special effects:
  - [ ] EKG-93-b3-44 → "Medical Scanner" artifact (+5% all rewards)
  - [ ] SHIELD → "Zero-Day Exploit" artifact (+10% Exploit find rate)
  - [ ] First of any Legendary → Permanent bonus

---

## Files Generated

1. **RARITY_ANALYSIS_REPORT.md** - Full detailed analysis with code examples
2. **RARITY_SUMMARY.md** - This quick reference (you are here)
3. **analyze_rarity.py** - Python script to generate classification
4. **visualize_rarity.py** - Visual charts and earnings projections
5. **notable_devices.py** - Interesting device examples

Run analysis:
```bash
uv run python analyze_rarity.py
uv run python visualize_rarity.py
uv run python notable_devices.py
```

---

**Bottom Line:** Current reward structure hits ~3.8 hours to Tier 2, slightly slower than 2-hour target. Consider additional bonuses (diversity, streaks) or slight base reward increase to reach 2-hour mark. Otherwise, balance looks good for long-term engagement.
