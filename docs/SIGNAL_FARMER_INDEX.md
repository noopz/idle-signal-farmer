# Signal Farmer Documentation Index

Complete documentation for the Signal Farmer idle game progression system.

---

## Quick Start

**New to Signal Farmer?** Start here:
1. Read [SIGNAL_FARMER_DESIGN.md](SIGNAL_FARMER_DESIGN.md) for game concept
2. Check [SIGNAL_FARMER_QUICK_REF.md](SIGNAL_FARMER_QUICK_REF.md) for progression overview
3. Review [SIGNAL_FARMER_PROGRESSION.md](SIGNAL_FARMER_PROGRESSION.md) for detailed balance

**Ready to implement?** Use these:
- [SIGNAL_FARMER_CONSTANTS.h](SIGNAL_FARMER_CONSTANTS.h) - Copy constants into code
- [SIGNAL_FARMER_IMPLEMENTATION.md](SIGNAL_FARMER_IMPLEMENTATION.md) - Implementation guide
- [SIGNAL_FARMER_TEST_PLAN.md](SIGNAL_FARMER_TEST_PLAN.md) - Testing checklist

---

## Document Overview

### 📐 Design Documents

#### [SIGNAL_FARMER_DESIGN.md](SIGNAL_FARMER_DESIGN.md) (366 lines)
**Original game design document**

- Core concept: Idle game with BLE signal collection
- Resource types (Cycles, Ghosts, Exploits, CRED)
- 8 tier locations (The Squat → The Omninet)
- BLE device → resource mapping
- Screen layouts and visual style
- Balancing philosophy

**Read this first** to understand the game vision.

---

#### [SIGNAL_FARMER_PROGRESSION.md](SIGNAL_FARMER_PROGRESSION.md) (316 lines)
**Complete 8-tier progression specification**

- Data foundation (51K signals, 472 devices, 57 min)
- 8-tier unlock table with timing
- Earning rates by tier
- Within-tier upgrade costs (all 8 tiers)
- Ghost economy calculations
- Prestige system
- Balancing notes and design principles

**Use this** for complete progression balance.

---

### 📊 Quick Reference

#### [SIGNAL_FARMER_QUICK_REF.md](SIGNAL_FARMER_QUICK_REF.md) (200 lines)
**At-a-glance reference for developers**

- 8-tier table (one screen)
- Upgrade costs summary
- Key numbers (earning rates, rarity distribution)
- Progression pacing overview
- Implementation constants (C code snippets)
- Balancing philosophy recap

**Use this** when you need quick answers during implementation.

---

### 💻 Implementation

#### [SIGNAL_FARMER_CONSTANTS.h](SIGNAL_FARMER_CONSTANTS.h) (374 lines)
**Ready-to-use C header file**

Contains all constants needed for implementation:
- `TIER_UNLOCK_CYCLES[]` - Unlock costs
- `TIER_UNLOCK_GHOSTS[]` - Ghost requirements
- `TIER_RSSI_THRESHOLD[]` - Antenna sensitivity
- `TIER_PROCESSOR_MULT[]` - Speed multipliers
- `TIER_UPGRADE_BASE[]` - Upgrade costs
- `RARITY_CYCLES[]` - Reward values
- `RARITY_GHOST_CHANCE[]` - Drop rates
- Plus comments explaining each constant

**Copy this** directly into your codebase.

---

#### [SIGNAL_FARMER_IMPLEMENTATION.md](SIGNAL_FARMER_IMPLEMENTATION.md) (794 lines)
**Step-by-step implementation guide**

- Component architecture
- State management
- BLE integration
- Save/load system
- UI screens
- Code examples
- Testing recommendations

**Follow this** to build the system.

---

### 🧪 Testing

#### [SIGNAL_FARMER_TEST_PLAN.md](SIGNAL_FARMER_TEST_PLAN.md) (455 lines)
**Comprehensive test plan**

- Test environment setup
- 15 detailed test cases
- Tier-by-tier progression tests
- Ghost economy validation
- Upgrade system tests
- End-to-end playthrough tests
- Edge cases and stress tests
- Acceptance criteria
- Test data collection templates

**Use this** to validate your implementation.

---

## Key Numbers at a Glance

### Target Playtime
**8 hours total** to unlock all 8 tiers

### Earning Rates
- **Base:** 1.85M cycles/hour
- **Early game:** 2.17M cycles/hour (with first discoveries)
- **Tier 1:** 532K cycles/hour (24% visibility)
- **Tier 8:** 2.82M cycles/hour (100% visibility, 1.5× processor)

### Signal Data
- **14.9 signals/second** (busy area)
- **~500 new devices/hour** (fresh area)

### Rarity Distribution
| Rarity | Frequency | Cycles | Ghosts |
|--------|-----------|--------|--------|
| Common | 77% | 6 | 0% |
| Uncommon | 13% | 45 | 5% |
| Rare | 8% | 150 | 25% |
| Epic | 2% | 600 | 100% (×2) |
| Legendary | <1% | 1,500 | 100% (×5) |

### 8-Tier Summary
| # | Name | Unlock ⟳ | Unlock Φ | Time | Total |
|---|------|----------|----------|------|-------|
| 1 | The Squat | 0 | 0 | 0:00 | 0:00 |
| 2 | The Node | 10K | 0 | 0:30 | 0:30 |
| 3 | The Subnet | 75K | 0 | 0:45 | 1:15 |
| 4 | The Mesh | 600K | 0 | 1:15 | 2:30 |
| 5 | The Grid | 4.0M | 50 | 1:30 | 4:00 |
| 6 | The Nexus | 15M | 200 | 1:30 | 5:30 |
| 7 | The Lattice | 50M | 500 | 1:30 | 7:00 |
| 8 | The Omninet | 150M | 1000 | 1:00 | 8:00 |

---

## Reading Guide by Role

### Game Designer
1. [SIGNAL_FARMER_DESIGN.md](SIGNAL_FARMER_DESIGN.md) - Vision
2. [SIGNAL_FARMER_PROGRESSION.md](SIGNAL_FARMER_PROGRESSION.md) - Balance
3. [SIGNAL_FARMER_QUICK_REF.md](SIGNAL_FARMER_QUICK_REF.md) - Summary

### Developer
1. [SIGNAL_FARMER_QUICK_REF.md](SIGNAL_FARMER_QUICK_REF.md) - Overview
2. [SIGNAL_FARMER_CONSTANTS.h](SIGNAL_FARMER_CONSTANTS.h) - Constants
3. [SIGNAL_FARMER_IMPLEMENTATION.md](SIGNAL_FARMER_IMPLEMENTATION.md) - Code guide

### QA Tester
1. [SIGNAL_FARMER_QUICK_REF.md](SIGNAL_FARMER_QUICK_REF.md) - What to expect
2. [SIGNAL_FARMER_TEST_PLAN.md](SIGNAL_FARMER_TEST_PLAN.md) - Test cases
3. [SIGNAL_FARMER_PROGRESSION.md](SIGNAL_FARMER_PROGRESSION.md) - Expected values

### Product Manager
1. [SIGNAL_FARMER_DESIGN.md](SIGNAL_FARMER_DESIGN.md) - Feature overview
2. [SIGNAL_FARMER_PROGRESSION.md](SIGNAL_FARMER_PROGRESSION.md) - Engagement metrics
3. [SIGNAL_FARMER_TEST_PLAN.md](SIGNAL_FARMER_TEST_PLAN.md) - Success criteria

---

## Data Sources

All calculations based on real BLE scanning data:

**File:** `ble_log.csv`
- **Signals:** 51,067 total
- **Duration:** 57 minutes
- **Unique devices:** 472
- **Signal rate:** 14.9 sig/sec
- **Location:** Urban environment (busy area)

**RSSI Distribution:**
- -100 to -90 dBm: 20.2%
- -90 to -80 dBm: 37.2%
- -80 to -70 dBm: 18.3%
- -70 to -60 dBm: 13.3%
- -60 to -50 dBm: 8.9%
- Better than -50 dBm: 2.2%

**Manufacturer Distribution:**
- Apple (0x004C): ~60%
- Samsung (0x0075): ~15%
- Unknown: ~10%
- Other: ~15%

---

## Change Log

### 2024-12-26: Initial Progression Calculation
- Analyzed BLE log data (51K signals)
- Calculated 8-tier progression (8-hour target)
- Created 6 documentation files
- Defined all constants and balance values

---

## Related Documentation

### Core Game Design
- [DESIGN.md](DESIGN.md) - Main BLE Pokemon collector design
- [README.md](../README.md) - Project overview
- [components/display/README.md](../components/display/README.md) - UI system

### BLE Analysis
- [BLE_IMPROVEMENT_PLAN.md](BLE_IMPROVEMENT_PLAN.md)
- [guide-ble-scanning.md](guide-ble-scanning.md)
- [guide-rssi-proximity.md](guide-rssi-proximity.md)

### Resource System
- [RESOURCE_SYSTEM_INDEX.md](RESOURCE_SYSTEM_INDEX.md)
- [RESOURCE_RARITY_SYSTEM.md](RESOURCE_RARITY_SYSTEM.md)
- [REWARD_DECISION_TREE.md](REWARD_DECISION_TREE.md)

---

## Questions?

For implementation questions or balance concerns, refer to:
- **Balance issues:** See [SIGNAL_FARMER_PROGRESSION.md](SIGNAL_FARMER_PROGRESSION.md) "Balancing Notes"
- **Code questions:** See [SIGNAL_FARMER_IMPLEMENTATION.md](SIGNAL_FARMER_IMPLEMENTATION.md)
- **Testing issues:** See [SIGNAL_FARMER_TEST_PLAN.md](SIGNAL_FARMER_TEST_PLAN.md)

---

**Last Updated:** 2024-12-26
**Status:** ✓ Complete - Ready for implementation
