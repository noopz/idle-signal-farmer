# Reward System Decision Tree

**Quick visual guide for determining device rarity and rewards**

---

## Flow 1: Device Scan → Rarity Classification

```
BLE Advertisement Received
         │
         ├─→ Parse manufacturer_id
         │   │
         │   ├─→ 0x004C (Apple) ──────────────→ Base Score: 0
         │   ├─→ 0x0075 (Samsung) ─────────────→ Base Score: 0
         │   ├─→ 0x00E0 (Google) ──────────────→ Base Score: 0
         │   ├─→ 0x0006, 0x0046, etc. ─────────→ Base Score: 10
         │   ├─→ 0x0310, 0x0087 (Fit/Garmin) ──→ Base Score: 20
         │   ├─→ 0x0499 (Ruuvi) ───────────────→ Base Score: 40
         │   ├─→ 0xFFFF (Invalid) ─────────────→ Base Score: 80 ⭐
         │   ├─→ 0x0000 (Unknown) ─────────────→ Base Score: 60 → Special Analysis
         │   └─→ Other ────────────────────────→ Base Score: 15
         │
         ├─→ Parse service UUIDs
         │   │
         │   ├─→ 0x1800, 0x1801 (Generic) ─────→ +0
         │   ├─→ 0x180A, 0x180D (Standard) ────→ +10
         │   ├─→ 0x1820, 0x1808 (Special std) ─→ +15
         │   ├─→ 0xFE9F, 0xFEAA (Google) ──────→ +10
         │   ├─→ 0xFC00-0xFEFF (Proprietary) ──→ +30-40
         │   ├─→ 0x3456 (SHIELD) ──────────────→ +50 ⭐⭐⭐
         │   └─→ <0x1800 (Custom) ──────────────→ +50 ⭐⭐
         │
         ├─→ Check data richness
         │   │
         │   ├─→ Has device name ───────────────→ +5
         │   ├─→ Mfr data >20 bytes ────────────→ +15
         │   ├─→ Mfr data 10-20 bytes ──────────→ +10
         │   ├─→ Mfr data 1-9 bytes ────────────→ +5
         │   └─→ No mfr data ────────────────────→ +0
         │
         ├─→ Check confidence
         │   │
         │   ├─→ Confidence ≥80 ─────────────────→ +20
         │   ├─→ Confidence 60-79 ───────────────→ +10
         │   └─→ Confidence <60 ─────────────────→ +5
         │
         └─→ SUM ALL SCORES
             │
             ├─→ Total ≥80 ──→ ★★★★★ LEGENDARY (Rarity 5)
             ├─→ Total 60-79 → ★★★★☆ EPIC (Rarity 4)
             ├─→ Total 40-59 → ★★★☆☆ RARE (Rarity 3)
             ├─→ Total 20-39 → ★★☆☆☆ UNCOMMON (Rarity 2)
             └─→ Total <20 ──→ ★☆☆☆☆ COMMON (Rarity 1)
```

---

## Flow 2: Unknown Manufacturer (0x0000) Special Logic

```
mfr_id = 0x0000
    │
    └─→ Base Score: 60
        │
        ├─→ Has service UUIDs?
        │   │
        │   ├─→ NO ──────────────────────────────→ -20 (probably simple device)
        │   └─→ YES ─→ Check if custom
        │              │
        │              ├─→ Standard only ────────→ -10
        │              └─→ Has custom UUID ──────→ +20 ⭐
        │
        ├─→ Has recognizable name?
        │   │
        │   ├─→ "FELLOW", "Ember" ──────────────→ -30 (known brand)
        │   ├─→ "EKG-", medical pattern ────────→ +10 (interesting)
        │   └─→ Empty/random ───────────────────→ +0
        │
        └─→ Random MAC + no name + no services?
            │
            ├─→ YES ──→ Likely privacy-mode Apple → Final Score: 40 (Rare)
            └─→ NO ───→ Use calculated score

Final Score:
    ≥80 → Legendary
    60-79 → Epic
    40-59 → Rare
    20-39 → Uncommon
    <20 → Common
```

---

## Flow 3: First Catch → Reward Calculation

```
New Device Detected (First Catch)
    │
    ├─→ Get base reward from rarity
    │   │
    │   ├─→ ★☆☆☆☆ → 10 Signal, 5 Fragments, 0 Essence
    │   ├─→ ★★☆☆☆ → 25 Signal, 10 Fragments, 0 Essence
    │   ├─→ ★★★☆☆ → 50 Signal, 20 Fragments, 1 Essence
    │   ├─→ ★★★★☆ → 100 Signal, 40 Fragments, 3 Essence
    │   └─→ ★★★★★ → 200 Signal, 80 Fragments, 10 Essence
    │
    ├─→ Apply RSSI multiplier
    │   │
    │   ├─→ ≥-40 dBm → ×3.0 (TOUCHING!)
    │   ├─→ -50 to -40 → ×2.5 (Very Close)
    │   ├─→ -60 to -50 → ×2.0 (Close)
    │   ├─→ -70 to -60 → ×1.5 (Medium)
    │   ├─→ -80 to -70 → ×1.2 (Far)
    │   ├─→ -90 to -80 → ×1.0 (Distant)
    │   └─→ <-90 dBm → ×0.8 (Very Distant)
    │
    ├─→ Apply diversity multiplier
    │   │
    │   └─→ (Manufacturers/5)×5% + (Services/10)×3% + Types×2% + RaritySet×10%
    │       Example: 15 mfrs, 20 services, 8 types, all rarities
    │       → 1.0 + 0.15 + 0.06 + 0.16 + 0.10 = 1.47x (×1.47)
    │
    ├─→ Apply discovery streak multiplier
    │   │
    │   ├─→ 10+ in 15min → ×3.0 (FRENZY!)
    │   ├─→ 5+ in 10min → ×2.0 (Hot Streak)
    │   ├─→ 3+ in 5min → ×1.5 (Discovery)
    │   └─→ <3 recent → ×1.0 (Normal)
    │
    ├─→ Apply artifact multiplier
    │   │
    │   └─→ Sum of all unlocked artifacts
    │       Example: SHIELD (+5%) + IPv6 (+8%) + Medical (+15%) = 1.28x
    │
    ├─→ Add special bonuses
    │   │
    │   ├─→ First rare manufacturer? → +50 Signal, +20 Fragments, +2 Essence
    │   ├─→ Medical device? → +300 Signal, +100 Fragments, +10 Essence
    │   ├─→ Custom UUID? → +50 Fragments
    │   ├─→ SHIELD device? → +100 Signal, +50 Fragments (first time)
    │   └─→ 0xFFFF (privacy)? → +5 Essence
    │
    └─→ Check for artifact unlock
        │
        ├─→ SHIELD (UUID 0x3456)? → Unlock "SHIELD Prototype" (+5% Signal forever)
        ├─→ Medical UUID? → Unlock "Medical Monitor" (+15% health devices)
        ├─→ IPv6 service? → Unlock "IPv6 Pioneer" (+8% IoT devices)
        ├─→ 0xFFFF mfr? → Unlock "Privacy Phantom" (+5% Essence)
        ├─→ 0x0000 + custom UUID? → Unlock "Unknown Entity" (+10% unknown)
        └─→ 100th device? → Unlock "The Collector" (+10% all)

FINAL REWARD:
    Display total Signal, Fragments, Essence
    Show artifact unlock animation if applicable
    Update player wallet
```

---

## Flow 4: Re-Sighting → Reward Calculation

```
Known Device Detected (Re-Sighting)
    │
    └─→ Base: 1 Signal
        │
        ├─→ Check proximity bonus
        │   │
        │   ├─→ ≥-50 dBm → +5 Signal, +1 Fragment
        │   ├─→ -60 to -50 → +3 Signal
        │   ├─→ -70 to -60 → +1 Signal
        │   └─→ <-70 dBm → +0
        │
        ├─→ Check rarity bonus
        │   │
        │   ├─→ ★★★★☆ or ★★★★★ → +5 Signal, +2 Fragments
        │   ├─→ ★★★☆☆ → +2 Signal, +1 Fragment
        │   └─→ ★☆☆☆☆ or ★★☆☆☆ → +0
        │
        ├─→ Check daily sighting limit
        │   │
        │   ├─→ <50 sightings today → Full reward
        │   ├─→ 50-99 sightings → 50% reward
        │   └─→ ≥100 sightings → 0 reward (capped)
        │
        └─→ Apply artifact multiplier
            │
            └─→ Total artifact bonus (e.g., 1.28x)

FINAL REWARD:
    Usually 1-10 Signal per re-sighting
    Rare devices or close proximity = better rewards
```

---

## Flow 5: Special Device Detection

```
                Device Scanned
                      │
                      ├─→ Is it Apple (0x004C)?
                      │   │
                      │   ├─→ Type byte 0x10 (Nearby) ────→ COMMON ★☆☆☆☆
                      │   ├─→ Type byte 0x07 (AirPods) ───→ UNCOMMON ★★☆☆☆ + Audio Achievement
                      │   ├─→ Type byte 0x12 (FindMy) ────→ RARE ★★★☆☆ + Tracker Achievement
                      │   ├─→ Type byte 0x0C (Handoff) ───→ UNCOMMON ★★☆☆☆
                      │   └─→ Type byte 0x01 (iBeacon) ───→ RARE ★★★☆☆ + Beacon Master Artifact
                      │
                      ├─→ Is it SHIELD (UUID 0x3456)?
                      │   │
                      │   └─→ YES ────────────────────────→ LEGENDARY ★★★★★
                      │                                      + SHIELD Prototype Artifact (first)
                      │                                      + Mystery Cluster Achievement
                      │                                      + 200 Signal, 80 Fragments, 10 Essence
                      │
                      ├─→ Has medical UUID?
                      │   │
                      │   ├─→ 0x1808 (Glucose) ──────────→ LEGENDARY ★★★★★
                      │   ├─→ 0x180D (Heart Rate) ───────→ RARE ★★★☆☆
                      │   ├─→ 0x1822 (Pulse Ox) ─────────→ EPIC ★★★★☆
                      │   └─→ Medical Monitor Artifact (first)
                      │
                      ├─→ Has environmental UUID?
                      │   │
                      │   └─→ 0xFCE0 (Aranet4) ─────────→ EPIC ★★★★☆
                      │                                     + Environmental Oracle Artifact
                      │                                     + Unlock Env Stats Screen
                      │
                      ├─→ Manufacturer 0xFFFF?
                      │   │
                      │   └─→ YES ──────────────────────→ LEGENDARY ★★★★★
                      │                                    + Privacy Phantom Artifact
                      │                                    + 5 Essence bonus
                      │
                      └─→ Manufacturer 0x0000 + custom UUID?
                          │
                          └─→ YES ──────────────────────→ RARE/EPIC ★★★☆☆/★★★★☆
                                                           + Unknown Entity Artifact
```

---

## Flow 6: Achievement/Milestone Triggers

```
Collection Updated
    │
    ├─→ Total devices = 25/50/100/250/500?
    │   │
    │   └─→ YES → Award Essence (5/5/10/20/50)
    │
    ├─→ Manufacturer count = 5/10/15/20?
    │   │
    │   └─→ YES → Award Fragments (25/50/100/200)
    │
    ├─→ Service UUID count = 10/25/50?
    │   │
    │   └─→ YES → Award Fragments (15/40/100)
    │
    ├─→ Complete manufacturer set?
    │   │
    │   ├─→ Big 3 (Apple/Samsung/Google) ──→ +100 Signal, +30 Fragments
    │   ├─→ Audio (Bose/Sony/Beats) ────────→ +150 Signal, +40 Fragments, +3 Essence
    │   └─→ Fitness (Fitbit/Garmin/Polar) ─→ +200 Signal, +60 Fragments, +5 Essence
    │
    ├─→ All rarity tiers collected?
    │   │
    │   └─→ YES → +10% Essence gain permanently
    │
    └─→ 10 legendary devices?
        │
        └─→ YES → +20% Essence gain permanently + "Legendary Finder" title
```

---

## Flow 7: Proximity Achievement Tree

```
RSSI Detected
    │
    ├─→ ≥-40 dBm (TOUCHING)
    │   │
    │   └─→ First time? → "Close Encounter" (+50 Signal, +10 Fragments)
    │
    ├─→ ≥-50 dBm (VERY CLOSE)
    │   │
    │   └─→ 10 times? → "Proximity Hunter" (+100 Signal, +25 Fragments, +2 Essence)
    │
    ├─→ <-90 dBm (VERY DISTANT)
    │   │
    │   └─→ 100 times? → "Urban Explorer" (Unlock Long Range Scanner upgrade)
    │
    └─→ Scanned at all RSSI tiers?
        │
        └─→ YES → "Signal Master" (+500 Signal, +100 Fragments, +10 Essence)
```

---

## Quick Decision Matrix: "What Rarity Is This Device?"

| Condition | Likely Rarity |
|-----------|---------------|
| iPhone broadcasting Nearby Info (0x10) | ★☆☆☆☆ Common |
| Samsung phone, basic services | ★☆☆☆☆ Common |
| Named smart mug/kettle (FELLOW, Ember) | ★★☆☆☆ Uncommon |
| AirPods (Apple type 0x07) | ★★☆☆☆ Uncommon |
| Fitbit, Garmin fitness tracker | ★★★☆☆ Rare |
| Device with IPv6 service (0x1820) | ★★★☆☆ Rare |
| AirTag (Apple FindMy 0x12) | ★★★☆☆ Rare |
| Aranet4 CO₂ sensor (0xFCE0) | ★★★★☆ Epic |
| Unknown device with custom UUID | ★★★★☆ Epic |
| SHIELD device (0x3456) | ★★★★★ Legendary |
| Medical glucose meter (0x1808) | ★★★★★ Legendary |
| 0xFFFF manufacturer (privacy device) | ★★★★★ Legendary |
| Medical + custom UUID + 0x0000 mfr | ★★★★★ Legendary |

---

## Multiplier Stacking Example

**Scenario**: Legendary SHIELD device at close range with good bonuses

```
Base Reward (★★★★★):
    200 Signal, 80 Fragments, 10 Essence

× RSSI (-55 dBm, Very Close):
    200 × 2.5 = 500 Signal
    80 × 2.5 = 200 Fragments
    (Essence not multiplied by RSSI)

× Diversity (15 mfrs, 20 services, 8 types, all rarities):
    +15% +6% +16% +10% = 1.47x
    500 × 1.47 = 735 Signal
    200 × 1.47 = 294 Fragments
    10 × 1.47 = 14 Essence

× Discovery Streak (5 in 10 min):
    735 × 2.0 = 1,470 Signal
    294 × 1.5 = 441 Fragments
    14 × 1.0 = 14 Essence (no streak bonus on Essence)

× Artifacts (SHIELD +5%, IPv6 +8%, Medical +15%):
    1.28x total
    1,470 × 1.28 = 1,882 Signal
    441 × 1.28 = 565 Fragments
    14 × 1.28 = 18 Essence

+ Special Bonuses:
    SHIELD device: +100 Signal, +50 Fragments
    Custom UUID: +50 Fragments
    Privacy (0xFFFF): +5 Essence

FINAL TOTAL:
    1,982 Signal
    665 Data Fragments
    23 Essence
    + SHIELD Prototype Artifact Unlock (+5% Signal forever)

Player sees: "LEGENDARY FIND! You earned nearly 2000 Signal!"
```

---

## Anti-Exploit Safeguards

```
Check for Exploits:
    │
    ├─→ Same device seen >100 times today?
    │   └─→ YES → Cap re-sighting rewards to 0
    │
    ├─→ Same MAC seen >10 times per minute?
    │   └─→ YES → Ignore for 5 minutes (prevent farming)
    │
    ├─→ RSSI suspiciously perfect (-40 dBm constantly)?
    │   └─→ YES → Flag for review, reduce multiplier
    │
    ├─→ Discovery streak >15 in 15 min?
    │   └─→ YES → Possible teleportation/spoofing, cap bonuses
    │
    └─→ 10+ legendary devices in 1 hour?
        └─→ YES → Unlikely natural, apply diminishing returns
```

---

**End of Decision Tree**

Use this as a quick reference when implementing or debugging the reward system!
