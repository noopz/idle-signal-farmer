# Resource/Rarity System - Documentation Index

**Complete guide to the BLE Pokédex reward system**

---

## Overview

This resource/rarity system transforms passive BLE scanning into an engaging collection game with meaningful rewards at all levels. The system is based on analysis of **25,150 real BLE advertisements** to ensure realistic balancing.

---

## Core Design Documents

### 1. [RESOURCE_RARITY_SYSTEM.md](./RESOURCE_RARITY_SYSTEM.md) - **Main Design**
**📚 Comprehensive 150+ page design document**

**Covers**:
- Three-tier currency system (Signal, Data Fragments, Essence)
- Rarity classification (1-5 stars) based on real BLE data
- RSSI proximity multipliers
- Diversity bonus system
- Artifact devices (permanent bonuses)
- Complete reward calculation formulas
- Real-world examples from actual BLE log data
- Implementation guidelines

**Read this first** for complete understanding of the system.

---

### 2. [RESOURCE_SYSTEM_QUICK_REF.md](./RESOURCE_SYSTEM_QUICK_REF.md) - **Implementation Reference**
**⚡ Quick copy-paste code snippets**

**Contains**:
- Ready-to-use C functions
- Lookup tables (manufacturer scores, service UUID scores)
- Complete reward calculation algorithm
- Artifact detection patterns
- Data structures
- Expected balancing numbers
- Implementation priority checklist

**Use this** when actually writing code.

---

### 3. [REWARD_DECISION_TREE.md](./REWARD_DECISION_TREE.md) - **Visual Flowcharts**
**🌳 Visual decision trees and flow diagrams**

**Shows**:
- Device scan → rarity classification flow
- Unknown manufacturer (0x0000) special logic
- First catch → reward calculation flow
- Re-sighting → reward calculation flow
- Special device detection (SHIELD, medical, Apple types)
- Achievement/milestone triggers
- Proximity achievement tree
- Multiplier stacking examples

**Use this** to understand the logic visually or debug edge cases.

---

### 4. [REWARD_TEST_CASES.md](./REWARD_TEST_CASES.md) - **Test Cases**
**✅ Real-world test scenarios with expected outputs**

**Includes**:
- 15 detailed test cases based on actual BLE data
- Expected inputs and outputs
- Test assertions
- Batch test runner template
- Performance benchmarks
- Integration test example

**Use this** to verify your implementation is correct.

---

## Quick Start Guide

### Step 1: Understand the System (30 minutes)
1. Read **Executive Summary** in [RESOURCE_RARITY_SYSTEM.md](./RESOURCE_RARITY_SYSTEM.md)
2. Skim **Table of Contents** to understand structure
3. Read **Section 7: Real-World Examples** to see it in action

### Step 2: Design Review (1 hour)
1. Read **Section 2: Rarity Classification** - How stars are calculated
2. Read **Section 3: RSSI Proximity Multipliers** - How distance affects rewards
3. Read **Section 4: Bonus Multiplier System** - Diversity and streaks
4. Read **Section 5: Artifact Devices** - Permanent bonuses

### Step 3: Implementation Planning (30 minutes)
1. Review **Section 8: Implementation Guidelines** in main doc
2. Check **Implementation Priority Order** in [RESOURCE_SYSTEM_QUICK_REF.md](./RESOURCE_SYSTEM_QUICK_REF.md)
3. Review **Data Structures** needed

### Step 4: Start Coding (varies)
1. Copy functions from [RESOURCE_SYSTEM_QUICK_REF.md](./RESOURCE_SYSTEM_QUICK_REF.md)
2. Use [REWARD_DECISION_TREE.md](./REWARD_DECISION_TREE.md) for logic flow
3. Test with cases from [REWARD_TEST_CASES.md](./REWARD_TEST_CASES.md)

---

## Key Concepts

### Currency Types

| Currency | Use Case | Earning Rate |
|----------|----------|--------------|
| **Signal** 🔋 | Common upgrades, consumables | 50-200/min in busy area |
| **Data Fragments** 📊 | Rare upgrades, unlocks | 20-100/hour |
| **Essence** ✨ | Legendary upgrades, endgame | 5-20/hour |

### Rarity Tiers

| Stars | Rarity | % Expected | Example Devices |
|-------|--------|------------|-----------------|
| ★☆☆☆☆ | Common | 50-60% | iPhones, Samsung phones |
| ★★☆☆☆ | Uncommon | 25-30% | AirPods, smart mugs |
| ★★★☆☆ | Rare | 10-15% | Fitbit, AirTags, IPv6 devices |
| ★★★★☆ | Epic | 3-7% | Aranet4 sensor, custom UUIDs |
| ★★★★★ | Legendary | <2% | Medical devices, SHIELD cluster |

### Multipliers Stack

Rewards are calculated by stacking multiple multipliers:

```
Base Reward (by rarity)
  × RSSI Multiplier (0.8x - 3.0x based on proximity)
  × Diversity Multiplier (1.0x - 2.0x based on collection variety)
  × Discovery Streak (1.0x - 3.0x for hot streaks)
  × Artifact Multiplier (1.0x - 1.5x from permanent bonuses)
  + Special Bonuses (medical device, custom UUID, etc.)
```

**Example**: Legendary device at close range with all bonuses active can yield **3000+ Signal**!

---

## Real-World Data Insights

The system is based on analysis of actual BLE captures:

### Dataset Statistics
- **Total advertisements**: 25,150
- **Unique devices**: 100+
- **Capture duration**: 68 minutes
- **Most common manufacturer**: Apple (21.8%)
- **Most common service**: 0xFFEE proprietary (41.1%)

### Key Findings Applied to Design

1. **SHIELD Mystery** (17.9% of service UUID ads)
   - 7 identical devices named "SHIELD"
   - Custom UUID 0x3456 (undocumented)
   - Invalid manufacturer 0xFFFF
   - **Classified as LEGENDARY** with artifact unlock

2. **Unknown Manufacturers** (42.8% of ads)
   - mfr_id = 0x0000 (no manufacturer data)
   - Includes simple IoT (mugs, sensors) and privacy devices
   - **Requires special sub-analysis** for rarity

3. **Apple Dominance** (21.8% of ads)
   - 100% were type 0x10 (Nearby Info)
   - NO AirPods, AirTags, or other types detected
   - **Finding rare Apple types should feel SPECIAL**

4. **RSSI Distribution**
   - Mean: -80.9 dBm
   - 43% were <-90 dBm (very distant)
   - Only 3.7% were >-50 dBm (very close)
   - **Close encounters are rare, should be rewarded**

5. **Service UUID Diversity**
   - Only 7 unique service UUIDs in entire dataset
   - 59.3% were proprietary (non-standard)
   - **Custom UUIDs are genuinely rare**

---

## Implementation Roadmap

### Phase 1: Core System (Week 1)
- [ ] Currency storage (NVS)
- [ ] Basic rarity calculation (manufacturer + service scoring)
- [ ] Base reward tables
- [ ] First catch vs re-sighting logic
- [ ] Simple UI display

**Test with**: Test Cases 1-3 (iPhone, FELLOW, Ember)

---

### Phase 2: Multipliers (Week 2)
- [ ] RSSI proximity multiplier
- [ ] Diversity tracking (manufacturers, services, types)
- [ ] Diversity multiplier calculation
- [ ] Reward calculation with multipliers

**Test with**: Test Cases 6-9 (re-sighting, diversity)

---

### Phase 3: Advanced Features (Week 3)
- [ ] Discovery streak detection
- [ ] Streak multiplier
- [ ] Artifact detection system
- [ ] Artifact unlocking
- [ ] Permanent bonus tracking

**Test with**: Test Cases 4-5, 8 (SHIELD, Aranet, streak)

---

### Phase 4: Special Cases (Week 4)
- [ ] Unknown manufacturer (0x0000) sub-analysis
- [ ] Apple type detection (AirPods, AirTags)
- [ ] Medical device detection
- [ ] Custom UUID bonus
- [ ] Special bonuses (first rare manufacturer, etc.)

**Test with**: Test Cases 12-14 (unknown, Apple special, medical)

---

### Phase 5: Polish & Balancing (Week 5)
- [ ] Daily sighting caps
- [ ] Anti-exploit safeguards
- [ ] Achievement system
- [ ] Time-based event multipliers
- [ ] UI polish (animations, sounds)
- [ ] Full integration testing

**Test with**: Test Cases 10-11, 15 (full stack, caps, high frequency)

---

## File Locations

### Documentation
```
docs/
├── RESOURCE_RARITY_SYSTEM.md       ← Main design (150+ pages)
├── RESOURCE_SYSTEM_QUICK_REF.md    ← Code snippets
├── REWARD_DECISION_TREE.md         ← Visual flowcharts
├── REWARD_TEST_CASES.md            ← Test cases
└── RESOURCE_SYSTEM_INDEX.md        ← This file
```

### Implementation (Suggested)
```
components/
├── rewards/
│   ├── include/
│   │   └── rewards.h               ← Public API
│   ├── rewards.c                   ← Main reward calculation
│   ├── rarity.c                    ← Rarity classification
│   ├── artifacts.c                 ← Artifact system
│   ├── diversity.c                 ← Diversity tracking
│   └── CMakeLists.txt
│
├── player/
│   ├── include/
│   │   └── player.h                ← Wallet, stats
│   ├── player.c                    ← Currency management
│   └── CMakeLists.txt
│
└── creature_storage/               ← Existing component
    └── creature_storage.c          ← Add diversity hooks
```

---

## Design Philosophy

### Making Commons Feel Rewarding
**Problem**: 50%+ of devices are common (iPhones, Samsungs)
**Solution**:
- Steady Signal income (1-10 per sighting)
- Re-sighting rewards (passive income)
- Contribute to diversity bonuses
- Build up to milestone achievements

**Result**: Commons never feel worthless, they're currency generators

---

### Making Rares Feel SPECIAL
**Problem**: Rare devices should create excitement
**Solution**:
- High base rewards (50-200 Signal)
- Proximity multipliers (up to 3x)
- Artifact unlocks (permanent bonuses)
- Special UI animations and sounds
- Unique badges/achievements

**Result**: Finding a medical device or SHIELD cluster feels like a jackpot

---

### Rewarding Exploration
**Problem**: Encourage players to explore diverse areas
**Solution**:
- Diversity multipliers (+63% with good collection)
- Discovery streaks (3x rewards for hot streaks)
- Manufacturer/service milestones
- Geographic variety bonuses (future)

**Result**: Walking through a mall → many manufacturers → better rewards

---

### Rewarding Proximity
**Problem**: Encourage players to approach devices
**Solution**:
- RSSI multipliers (0.8x distant → 3.0x touching)
- Proximity achievements
- Re-sighting bonuses for close encounters

**Result**: Walking past a device = small reward, approaching it = big reward

---

## Frequently Asked Questions

### Q: Why three currencies instead of one?
**A**: Creates depth and progression. Signal for frequent purchases, Fragments for meaningful upgrades, Essence for endgame content. Prevents inflation and gives each find appropriate value.

---

### Q: Why is manufacturer 0xFFFF rated so high (80 points)?
**A**: It's technically an invalid value (broadcast address). Devices using it are either:
1. Deliberately obfuscating identity (privacy-focused)
2. Custom/DIY devices
3. Rare gaming peripherals (SHIELD cluster)

All cases are interesting and unusual, worthy of legendary status.

---

### Q: Why cap re-sighting rewards at 100/day?
**A**: Prevents farming exploits. Player could sit next to one device all day and accumulate infinite currency. Cap ensures they must explore to keep earning.

---

### Q: Can multipliers stack infinitely?
**A**: Theoretically yes, but practically limited:
- RSSI: Capped at 3.0x (-40 dBm is physically very close)
- Diversity: Soft cap around 1.6-2.0x (hard to get 100+ manufacturers)
- Streak: Capped at 3.0x (Frenzy requires 10 in 15 min)
- Artifacts: Soft cap around 1.5x (limited artifact types)

**Max realistic stack**: ~20x (very rare scenario)

---

### Q: What if I want to tune the balancing?
**A**: All constants are easily adjustable:
1. **Base rewards**: Change `FIRST_CATCH_REWARDS[]` table
2. **RSSI tiers**: Adjust `get_rssi_multiplier()` breakpoints
3. **Rarity thresholds**: Change `score_to_rarity()` cutoffs
4. **Diversity bonuses**: Modify percentages in `calculate_diversity_multiplier()`

Run test cases after changes to verify balancing.

---

### Q: How do I add a new artifact?
**A**: Add to `ARTIFACTS[]` table in [RESOURCE_SYSTEM_QUICK_REF.md](./RESOURCE_SYSTEM_QUICK_REF.md):

```c
bool my_check_function(const device_fingerprint_t *fp) {
    // Your detection logic
    return (condition);
}

const artifact_def_t ARTIFACTS[] = {
    // ... existing artifacts
    {"My Artifact Name", my_check_function, 1.15f},
    {NULL, NULL, 1.0f}
};
```

---

### Q: What's the expected play session earnings?
**A**: Based on real data and balancing:

**15-minute mall walk**:
- Signal: 500-1200
- Fragments: 80-200
- Essence: 3-8

**1-hour active session**:
- Signal: 2000-5000
- Fragments: 400-1000
- Essence: 15-40

**Daily active play** (2-3 hours):
- Signal: 10,000-30,000
- Fragments: 2,000-6,000
- Essence: 50-150

---

## Contributing

### Adding Test Cases
1. Base on real BLE captures (see `ble_log.csv`)
2. Calculate expected outputs manually
3. Add to [REWARD_TEST_CASES.md](./REWARD_TEST_CASES.md)
4. Include assertions

### Updating Balancing
1. Modify constants in quick reference
2. Run all test cases
3. Update expected values in test cases
4. Document changes in main design doc

### Reporting Issues
- Include device fingerprint (manufacturer, services, RSSI)
- Show expected vs actual rewards
- Mention which test case fails

---

## Version History

**v1.0** (2025-12-23)
- Initial release
- Based on analysis of 25,150 BLE advertisements
- Complete design, implementation reference, decision trees, and test cases
- Covers all major features: rarity, multipliers, artifacts, bonuses

---

## Quick Links

| Document | Best For |
|----------|----------|
| [RESOURCE_RARITY_SYSTEM.md](./RESOURCE_RARITY_SYSTEM.md) | Understanding the full design |
| [RESOURCE_SYSTEM_QUICK_REF.md](./RESOURCE_SYSTEM_QUICK_REF.md) | Implementing the code |
| [REWARD_DECISION_TREE.md](./REWARD_DECISION_TREE.md) | Debugging edge cases |
| [REWARD_TEST_CASES.md](./REWARD_TEST_CASES.md) | Verifying correctness |

---

## Contact

Questions or suggestions? Update this documentation or create an issue in the project repository.

---

**Start with**: [RESOURCE_RARITY_SYSTEM.md](./RESOURCE_RARITY_SYSTEM.md) Section 7 (Real-World Examples)

**Jump to coding**: [RESOURCE_SYSTEM_QUICK_REF.md](./RESOURCE_SYSTEM_QUICK_REF.md)

**Happy collecting! 🔋📊✨**
