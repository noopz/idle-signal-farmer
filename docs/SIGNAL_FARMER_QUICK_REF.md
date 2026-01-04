# Signal Farmer - Quick Reference

## 8-Tier Progression at a Glance

| # | Name | RSSI | Visibility | Processor | Unlock ⟳ | Unlock Φ | Time+ | Total | ⟳/hour |
|---|------|------|------------|-----------|----------|----------|-------|-------|--------|
| 1 | The Squat | -70 | 24% | 1.0x | 0 | 0 | 0:00 | 0:00 | 532K |
| 2 | The Node | -80 | 43% | 1.0x | 10K | 0 | 0:30 | 0:30 | 930K |
| 3 | The Subnet | -85 | 62% | 1.0x | 75K | 0 | 0:45 | 1:15 | 1.34M |
| 4 | The Mesh | -90 | 80% | 1.0x | 600K | 0 | 1:15 | 2:30 | 1.62M |
| 5 | The Grid | -95 | 90% | 1.0x | 4.0M | 50 | 1:30 | 4:00 | 1.83M |
| 6 | The Nexus | -100 | 100% | 1.0x | 15M | 200 | 1:30 | 5:30 | 1.88M |
| 7 | The Lattice | -100 | 100% | 1.25x | 50M | 500 | 1:30 | 7:00 | 2.35M |
| 8 | The Omninet | -100 | 100% | 1.5x | 150M | 1000 | 1:00 | 8:00 | 2.82M |

**Total time to full unlock: 8 hours**

---

## Upgrade Costs Per Tier

Each tier has 3 categories (Antenna, Processor, Decoder) × 3 levels each.

Costs follow **1:3:9** ratio within each category.

| Tier | Tier Budget | Upgrade Pool | Lv1 Cost | Lv2 Cost | Lv3 Cost | Total/Category |
|------|-------------|--------------|----------|----------|----------|----------------|
| 1 | 10K | 6K | 154 | 462 | 1,385 | 2K |
| 2 | 65K | 39K | 1K | 3K | 9K | 13K |
| 3 | 525K | 315K | 8K | 24K | 73K | 105K |
| 4 | 3.4M | 2.04M | 52K | 157K | 471K | 680K |
| 5 | 11M | 6.6M | 169K | 508K | 1.52M | 2.2M |
| 6 | 35M | 21M | 538K | 1.62M | 4.85M | 7M |
| 7 | 100M | 60M | 1.54M | 4.62M | 13.8M | 20M |
| 8 | — | — | — | — | — | — |

---

## Key Numbers

### Base Earning Rates
- **Base:** 1.85M cycles/hour (no bonuses)
- **With first discoveries:** 2.17M cycles/hour (early game)
- **Late game:** ~1.88M cycles/hour (fewer new devices)

### Signal Rate
- **14.9 signals/second** (in busy area)
- **~500 new devices/hour** (fresh area)

### Rarity Distribution
| Rarity | % | Base ⟳ | Proximity (2x) | Ghosts |
|--------|---|--------|----------------|--------|
| Common | 77% | 6 | 12 | 0% |
| Uncommon | 13% | 45 | 90 | 5% |
| Rare | 8% | 150 | 300 | 25% |
| Epic | 2% | 600 | 1,200 | 100% (×2) |
| Legendary | <1% | 1,500 | 3,000 | 100% (×5) |

**First Discovery Bonus:** 20× base value

### Ghost Economy
- **Earning rate:** ~195 Φ/hour (busy area)
- **Total needed:** 1,750 Φ (Tiers 5-8)
- **Critical bottleneck:** Tier 8 requires 1,000 Φ (~5 hours of farming)

### RSSI Distribution
| Range | % of Signals | Cumulative |
|-------|--------------|------------|
| -50 or better | 2% | 2% |
| -60 to -50 | 9% | 11% |
| -70 to -60 | 13% | 24% |
| -80 to -70 | 18% | 43% |
| -90 to -80 | 37% | 80% |
| -100 to -90 | 20% | 100% |

---

## Progression Pacing

### Early Game (0-75 min)
- **Tiers 1-3**
- **Fast unlocks** (30-45 min each)
- **High discovery bonus** (+18% income)
- **Limited visibility** (24% → 62%)

### Mid Game (75 min - 4 hours)
- **Tiers 4-5**
- **Steady progression** (75-90 min each)
- **Medium discovery bonus** (+10% income)
- **Good visibility** (80% → 90%)
- **Ghosts start mattering** (Tier 5 costs 50 Φ)

### Late Game (4-8 hours)
- **Tiers 6-8**
- **Long grinds** (60-90 min each)
- **Low discovery bonus** (+2% income)
- **Full visibility** (100%)
- **Ghost-gated** (200-1000 Φ required)
- **Processor boost** (1.25x → 1.5x at Tiers 7-8)

---

## Implementation Constants

```c
// Tier unlock costs
const uint32_t TIER_UNLOCK_CYCLES[] = {
    0,           // Tier 1: The Squat
    10000,       // Tier 2: The Node
    75000,       // Tier 3: The Subnet
    600000,      // Tier 4: The Mesh
    4000000,     // Tier 5: The Grid
    15000000,    // Tier 6: The Nexus
    50000000,    // Tier 7: The Lattice
    150000000,   // Tier 8: The Omninet
};

const uint16_t TIER_UNLOCK_GHOSTS[] = {
    0,      // Tier 1
    0,      // Tier 2
    0,      // Tier 3
    0,      // Tier 4
    50,     // Tier 5
    200,    // Tier 6
    500,    // Tier 7
    1000,   // Tier 8
};

// RSSI thresholds (antenna sensitivity)
const int8_t TIER_RSSI_THRESHOLD[] = {
    -70,   // Tier 1
    -80,   // Tier 2
    -85,   // Tier 3
    -90,   // Tier 4
    -95,   // Tier 5
    -100,  // Tier 6
    -100,  // Tier 7
    -100,  // Tier 8
};

// Processor speed multipliers
const float TIER_PROCESSOR_MULT[] = {
    1.0f,   // Tier 1
    1.0f,   // Tier 2
    1.0f,   // Tier 3
    1.0f,   // Tier 4
    1.0f,   // Tier 5
    1.0f,   // Tier 6
    1.25f,  // Tier 7
    1.5f,   // Tier 8
};

// Upgrade base costs (multiply by 1, 3, 9 for levels)
const uint32_t TIER_UPGRADE_BASE[] = {
    154,        // Tier 1
    1000,       // Tier 2
    8077,       // Tier 3
    52308,      // Tier 4
    169231,     // Tier 5
    538462,     // Tier 6
    1538462,    // Tier 7
    0,          // Tier 8 (no upgrades)
};

// Rarity cycle rewards
const uint16_t RARITY_CYCLES[] = {
    6,      // Common
    45,     // Uncommon
    150,    // Rare
    600,    // Epic
    1500,   // Legendary
};

// Ghost drop rates (percentage)
const uint8_t RARITY_GHOST_CHANCE[] = {
    0,    // Common: 0%
    5,    // Uncommon: 5%
    25,   // Rare: 25%
    100,  // Epic: 100% (×2)
    100,  // Legendary: 100% (×5)
};

// First discovery multiplier
#define FIRST_DISCOVERY_MULT 20
```

---

## Balancing Philosophy

1. **RSSI gates early progression** - Can't just grind, need better antenna
2. **Discovery bonus creates natural pacing** - Fast early, slower late
3. **Ghosts prevent pure cycle farming** - Must hunt rare devices
4. **Processor boost rewards endgame** - Loyalty bonus for committed players
5. **60/40 split** - 60% for upgrades, 40% saved for next tier
6. **Geometric costs** - 1:3:9 creates meaningful choices within tier

---

For full details, see `docs/SIGNAL_FARMER_PROGRESSION.md`
