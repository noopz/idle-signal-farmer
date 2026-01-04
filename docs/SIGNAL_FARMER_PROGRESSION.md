# Signal Farmer - 8-Tier Progression System

**Design Target:** 8 hours total playtime to unlock all tiers
**Based on Real Data:** BLE log analysis (51,067 signals, 472 unique devices, 57 minutes)

---

## Data Foundation

### Session Statistics
- **Signal Rate:** 14.9 signals/sec
- **Discovery Rate:** 497 new devices/hour (in fresh area)
- **Base Earning:** 1,846,295 cycles/hour (without first discovery bonus)
- **Boosted Earning:** 2,170,527 cycles/hour (with first discovery 20x bonus)

### RSSI Distribution (Antenna Sensitivity Tiers)
| Range | Percentage | Cumulative |
|-------|------------|------------|
| Better than -50 dBm | 2.2% | 2.2% |
| -60 to -50 dBm | 8.9% | 11.1% |
| -70 to -60 dBm | 13.3% | 24.4% |
| -80 to -70 dBm | 18.3% | 42.7% |
| -90 to -80 dBm | 37.2% | 79.9% |
| -100 to -90 dBm | 20.2% | 100.0% |

### Rarity Distribution
| Rarity | Frequency | Base Cycles | With Proximity (2x avg) |
|--------|-----------|-------------|-------------------------|
| Common | 76.7% | 6 | 12 |
| Uncommon | 13.1% | 45 | 90 |
| Rare | 8.3% | 150 | 300 |
| Epic | 1.9% | 600 | 1,200 |
| Legendary | <0.1% | 1,500 | 3,000 |

**First Discovery Bonus:** 20x base value (one-time per unique device)

---

## 8-Tier Progression Table

| Tier | Name | RSSI Threshold | Signal Visibility | Processor Cap | Unlock Cost (⟳) | Unlock Cost (Φ) | Time from Previous | Cumulative Time |
|------|------|----------------|-------------------|---------------|-----------------|-----------------|-------------------|-----------------|
| 1 | **The Squat** | -70 dBm | 24.4% | 1.0x | 0 | 0 | Start | 0:00 |
| 2 | **The Node** | -80 dBm | 42.7% | 1.0x | 10,000 | 0 | 30 min | 0:30 |
| 3 | **The Subnet** | -85 dBm | 61.5% | 1.0x | 75,000 | 0 | 45 min | 1:15 |
| 4 | **The Mesh** | -90 dBm | 79.8% | 1.0x | 600,000 | 0 | 75 min | 2:30 |
| 5 | **The Grid** | -95 dBm | 90.0% | 1.0x | 4,000,000 | 50 | 90 min | 4:00 |
| 6 | **The Nexus** | -100 dBm | 100.0% | 1.0x | 15,000,000 | 200 | 90 min | 5:30 |
| 7 | **The Lattice** | -100 dBm | 100.0% | 1.25x | 50,000,000 | 500 | 90 min | 7:00 |
| 8 | **The Omninet** | -100 dBm | 100.0% | 1.5x | 150,000,000 | 1,000 | 60 min | 8:00 |

---

## Earning Rates by Tier

| Tier | Name | Visibility | Processor | Discovery Bonus | Est. Earning Rate | Notes |
|------|------|------------|-----------|-----------------|-------------------|-------|
| 1 | The Squat | 24.4% | 1.0x | +18% | **531,585 ⟳/hr** | Weak antenna, lots of new devices |
| 2 | The Node | 42.7% | 1.0x | +18% | **930,274 ⟳/hr** | Better antenna, still discovering |
| 3 | The Subnet | 61.5% | 1.0x | +18% | **1,339,856 ⟳/hr** | Good coverage, discovery slowing |
| 4 | The Mesh | 79.8% | 1.0x | +10% | **1,620,678 ⟳/hr** | Wide net, fewer new devices |
| 5 | The Grid | 90.0% | 1.0x | +10% | **1,827,832 ⟳/hr** | Near-total coverage |
| 6 | The Nexus | 100.0% | 1.0x | +2% | **1,883,221 ⟳/hr** | All signals, mostly duplicates |
| 7 | The Lattice | 100.0% | 1.25x | +2% | **2,354,026 ⟳/hr** | Speed boost kicks in |
| 8 | The Omninet | 100.0% | 1.5x | +2% | **2,824,831 ⟳/hr** | Maximum efficiency |

**Discovery Bonus Decay:**
- **Early game (Tiers 1-3):** +18% from first discoveries (lots of new devices)
- **Mid game (Tiers 4-5):** +10% from first discoveries (slowing down)
- **Late game (Tiers 6-8):** +2% from first discoveries (mostly seen everything)

---

## Within-Tier Upgrade Costs

Each tier has **3 upgrade categories** × **3 levels** = **9 total upgrades**

Costs follow a **1:3:9 geometric progression** within each category:
- Level 1: Base cost
- Level 2: 3× base cost
- Level 3: 9× base cost

### Tier 1: The Squat (Budget: 10,000 ⟳)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | 154 ⟳ | 462 ⟳ | 1,385 ⟳ | 2,000 ⟳ | +5% / +10% / +15% RSSI range |
| **Processor** | 154 ⟳ | 462 ⟳ | 1,385 ⟳ | 2,000 ⟳ | +5% / +10% / +15% scan speed |
| **Decoder** | 154 ⟳ | 462 ⟳ | 1,385 ⟳ | 2,000 ⟳ | +5% / +10% / +15% cycle yield |

**Total upgrade cost:** 6,000 ⟳ (60% of tier budget)
**Remaining for next tier:** 4,000 ⟳ (40% of tier budget)

---

### Tier 2: The Node (Budget: 65,000 ⟳)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | 1,000 ⟳ | 3,000 ⟳ | 9,000 ⟳ | 13,000 ⟳ | +10% / +20% / +35% RSSI range |
| **Processor** | 1,000 ⟳ | 3,000 ⟳ | 9,000 ⟳ | 13,000 ⟳ | +10% / +20% / +35% scan speed |
| **Decoder** | 1,000 ⟳ | 3,000 ⟳ | 9,000 ⟳ | 13,000 ⟳ | +10% / +20% / +35% cycle yield |

**Total upgrade cost:** 39,000 ⟳
**Remaining for next tier:** 26,000 ⟳

---

### Tier 3: The Subnet (Budget: 525,000 ⟳)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | 8,077 ⟳ | 24,231 ⟳ | 72,692 ⟳ | 105,000 ⟳ | +15% / +30% / +50% RSSI range |
| **Processor** | 8,077 ⟳ | 24,231 ⟳ | 72,692 ⟳ | 105,000 ⟳ | +15% / +30% / +50% scan speed |
| **Decoder** | 8,077 ⟳ | 24,231 ⟳ | 72,692 ⟳ | 105,000 ⟳ | +15% / +30% / +50% cycle yield |

**Total upgrade cost:** 315,000 ⟳
**Remaining for next tier:** 210,000 ⟳

---

### Tier 4: The Mesh (Budget: 3,400,000 ⟳)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | 52,308 ⟳ | 156,923 ⟳ | 470,769 ⟳ | 680,000 ⟳ | +20% / +40% / +65% RSSI range |
| **Processor** | 52,308 ⟳ | 156,923 ⟳ | 470,769 ⟳ | 680,000 ⟳ | +20% / +40% / +65% scan speed |
| **Decoder** | 52,308 ⟳ | 156,923 ⟳ | 470,769 ⟳ | 680,000 ⟳ | +20% / +40% / +65% cycle yield |

**Total upgrade cost:** 2,040,000 ⟳
**Remaining for next tier:** 1,360,000 ⟳

---

### Tier 5: The Grid (Budget: 11,000,000 ⟳)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | 169,231 ⟳ | 507,692 ⟳ | 1,523,077 ⟳ | 2,200,000 ⟳ | +25% / +50% / +80% RSSI range |
| **Processor** | 169,231 ⟳ | 507,692 ⟳ | 1,523,077 ⟳ | 2,200,000 ⟳ | +25% / +50% / +80% scan speed |
| **Decoder** | 169,231 ⟳ | 507,692 ⟳ | 1,523,077 ⟳ | 2,200,000 ⟳ | +25% / +50% / +80% cycle yield |

**Total upgrade cost:** 6,600,000 ⟳
**Remaining for next tier:** 4,400,000 ⟳
**Ghost cost:** 50 Φ to unlock tier

---

### Tier 6: The Nexus (Budget: 35,000,000 ⟳)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | 538,462 ⟳ | 1,615,385 ⟳ | 4,846,154 ⟳ | 7,000,000 ⟳ | +30% / +60% / +100% RSSI range |
| **Processor** | 538,462 ⟳ | 1,615,385 ⟳ | 4,846,154 ⟳ | 7,000,000 ⟳ | +30% / +60% / +100% scan speed |
| **Decoder** | 538,462 ⟳ | 1,615,385 ⟳ | 4,846,154 ⟳ | 7,000,000 ⟳ | +30% / +60% / +100% cycle yield |

**Total upgrade cost:** 21,000,000 ⟳
**Remaining for next tier:** 14,000,000 ⟳
**Ghost cost:** 200 Φ to unlock tier

---

### Tier 7: The Lattice (Budget: 100,000,000 ⟳)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | 1,538,462 ⟳ | 4,615,385 ⟳ | 13,846,154 ⟳ | 20,000,000 ⟳ | +35% / +70% / +120% RSSI range |
| **Processor** | 1,538,462 ⟳ | 4,615,385 ⟳ | 13,846,154 ⟳ | 20,000,000 ⟳ | +35% / +70% / +120% scan speed |
| **Decoder** | 1,538,462 ⟳ | 4,615,385 ⟳ | 13,846,154 ⟳ | 20,000,000 ⟳ | +35% / +70% / +120% cycle yield |

**Total upgrade cost:** 60,000,000 ⟳
**Remaining for next tier:** 40,000,000 ⟳
**Ghost cost:** 500 Φ to unlock tier

---

### Tier 8: The Omninet (No Budget - Endgame)

| Category | Level 1 | Level 2 | Level 3 | Total | Effect |
|----------|---------|---------|---------|-------|--------|
| **Antenna** | N/A | N/A | N/A | N/A | Maxed out |
| **Processor** | N/A | N/A | N/A | N/A | 1.5x base speed |
| **Decoder** | N/A | N/A | N/A | N/A | Ultimate earning |

**Ghost cost:** 1,000 Φ to unlock tier
**This is the endgame tier - no further upgrades, just maximum earning potential**

---

## Ghost (Φ) Economy

Ghosts are a secondary currency earned from rare/epic devices. Required for late-tier unlocks.

### Ghost Earning Rates

| Rarity | Ghost Drop Chance | Expected Ghosts/Hour |
|--------|-------------------|----------------------|
| Common | 0% | 0 |
| Uncommon | 5% | ~40 |
| Rare | 25% | ~50 |
| Epic | 100% (×2) | ~100 |
| Legendary | 100% (×5) | ~5 (rare) |

**Estimated total:** ~195 Ghosts/hour in a busy area with mixed rarities

### Ghost Requirements

| Tier | Ghost Cost | Hours of Farming (at 195 Φ/hr) |
|------|------------|--------------------------------|
| 5 | 50 Φ | 15 min |
| 6 | 200 Φ | 1 hour |
| 7 | 500 Φ | 2.5 hours |
| 8 | 1,000 Φ | 5 hours |

**Total Ghosts needed:** 1,750 Φ
**Cumulative farming time:** ~9 hours (overlaps with cycle grinding)

---

## Prestige System (Optional Extension)

Once player reaches Tier 8, they can "Go Dark" (prestige):

### Prestige Rewards (CRED ◆)

Formula: `cred_earned = floor(log10(total_cycles) - 5)²`

| Total Lifetime Cycles | CRED Earned |
|-----------------------|-------------|
| 1 Million | 1 ◆ |
| 10 Million | 4 ◆ |
| 100 Million | 9 ◆ |
| 1 Billion | 16 ◆ |

### CRED Permanent Upgrades

| Upgrade | Cost | Effect |
|---------|------|--------|
| Quick Start | 5 ◆ | Start with 10,000 ⟳ |
| Signal Boost | 10 ◆ | +10% all cycle earnings (permanent) |
| Ghost Hunter | 15 ◆ | +25% Ghost find rate |
| Exploit Master | 25 ◆ | +50% Exploit find rate (unused currently) |
| Tier Skip | 50 ◆ | Start at Tier 2 (The Node) |
| Auto-Scan | 100 ◆ | Background scanning with screen off |

---

## Balancing Notes

### Time Breakdown (8 hours total)

| Phase | Duration | Tiers | Notes |
|-------|----------|-------|-------|
| **Early game** | 0:00 - 1:15 | 1-3 | Fast unlock pace, lots of discoveries |
| **Mid game** | 1:15 - 4:00 | 4-5 | Slowing down, entering grind |
| **Late game** | 4:00 - 8:00 | 6-8 | Long grinds, Ghost farming matters |

### Key Design Principles

1. **RSSI Thresholds:** Early tiers are heavily limited by antenna sensitivity
   - Tier 1 only sees 24% of signals (close devices only)
   - Each tier unlock expands the "net" you cast
   - By Tier 6, you see everything

2. **Discovery Bonus Impact:**
   - Early game: First discoveries are ~50% of devices → massive income boost
   - Late game: You've seen most devices → bonus fades to ~2%
   - This creates natural pacing without artificial gates

3. **Upgrade Scaling:**
   - 60% of each tier's budget goes to upgrades
   - 40% must be saved for next tier unlock
   - Geometric progression (1:3:9) creates meaningful choices

4. **Ghost Gating:**
   - Tiers 1-4: No Ghost requirement (cycles only)
   - Tiers 5-8: Increasing Ghost costs slow progression
   - Forces players to hunt rare devices, not just farm commons

5. **Processor Multiplier:**
   - Only kicks in at Tiers 7-8 (endgame)
   - Represents "efficiency at scale" - can process more signals
   - Rewards players who reach endgame with faster earning

### Expected Player Experience

- **0-30 min:** "This is fun! Unlocking stuff quickly"
- **30 min - 2 hours:** "Nice steady progression, upgrades feel impactful"
- **2-4 hours:** "Starting to grind, but next tier is in sight"
- **4-8 hours:** "Committed to finishing, Ghost hunting adds variety"
- **Post-8 hours:** "Do I prestige or just max out earnings?"

---

## Implementation Checklist

- [ ] Tier system with RSSI thresholds
- [ ] Signal visibility filtering based on RSSI
- [ ] Upgrade system (3 categories × 3 levels × 8 tiers)
- [ ] Ghost drop rates from rare devices
- [ ] Tier unlock UI (show costs, progress bars)
- [ ] Processor multiplier for Tiers 7-8
- [ ] Save/load tier progress and upgrade levels
- [ ] First discovery bonus tracking
- [ ] Prestige system (optional)

---

## Data Sources

- **BLE Log:** `ble_log.csv`
- **Analysis:** 51,067 signals over 57 minutes
- **Unique Devices:** 472
- **Signal Rate:** 14.9 sig/sec
- **RSSI Distribution:** Real-world measurements
- **Rarity Distribution:** Inferred from manufacturer data, service UUIDs, device names
