# Signal Farmer - Progression Test Plan

This document outlines test cases to validate the 8-tier progression system.

---

## Test Environment Setup

### Required Test Data
- **BLE Log:** `ble_log.csv` (51,067 signals)
- **Signal Rate:** 14.9 sig/sec (simulated or real scanning)
- **RSSI Distribution:** Based on real log (20% weak, 37% medium, 43% strong)
- **Rarity Distribution:** 77% common, 13% uncommon, 8% rare, 2% epic, <1% legendary

### Test Modes
1. **Simulation Mode:** Fast-forward time, inject test signals
2. **Real-World Mode:** Actual BLE scanning in busy area
3. **Replay Mode:** Replay BLE log at 1× or 10× speed

---

## Progression Balance Tests

### Test 1: Tier 1 → Tier 2 (Target: 30 minutes)

**Setup:**
- Start fresh game (Tier 1, no upgrades)
- RSSI threshold: -70 dBm (24.4% visibility)
- Expected earning: 532K cycles/hour

**Expected Behavior:**
- With 24.4% visibility and high first discovery bonus
- Should earn ~266K cycles in 30 minutes
- Need 10K to unlock Tier 2
- Should have ~256K left over for upgrades

**Test Cases:**
- [ ] Verify only signals ≥ -70 dBm are visible
- [ ] Verify first discovery bonus (20×) applied to new devices
- [ ] Verify unlock button appears at 10K cycles
- [ ] Measure actual time to unlock (target: 25-35 min)

**Pass Criteria:**
- Unlock Tier 2 in 25-35 minutes (within 20% of target)
- Have surplus cycles for at least 2-3 Tier 1 upgrades

---

### Test 2: Tier 2 → Tier 3 (Target: 45 minutes)

**Setup:**
- Start at Tier 2 (unlocked)
- RSSI threshold: -80 dBm (42.7% visibility)
- Expected earning: 930K cycles/hour

**Expected Behavior:**
- With 42.7% visibility
- Should earn ~697K cycles in 45 minutes
- Need 75K to unlock Tier 3
- Should have ~622K for upgrades

**Test Cases:**
- [ ] Verify only signals ≥ -80 dBm are visible
- [ ] Verify discovery bonus still significant (~18%)
- [ ] Verify can afford most Tier 2 upgrades before unlock
- [ ] Measure actual time to unlock (target: 40-50 min)

**Pass Criteria:**
- Unlock Tier 3 in 40-50 minutes
- Have upgraded at least 2 categories to Level 3

---

### Test 3: Tier 3 → Tier 4 (Target: 75 minutes)

**Setup:**
- Start at Tier 3
- RSSI threshold: -85 dBm (61.5% visibility)
- Expected earning: 1.34M cycles/hour

**Expected Behavior:**
- Should earn ~1.67M cycles in 75 minutes
- Need 600K to unlock Tier 4
- Should have ~1.07M for upgrades

**Test Cases:**
- [ ] Verify visibility expanded to 61.5%
- [ ] Verify discovery bonus starting to decline
- [ ] Verify can afford all Tier 3 upgrades
- [ ] Measure actual time to unlock (target: 70-85 min)

**Pass Criteria:**
- Unlock Tier 4 in 70-85 minutes
- Can max out all Tier 3 upgrades before moving on

---

### Test 4: Tier 4 → Tier 5 (Target: 90 minutes)

**Setup:**
- Start at Tier 4
- RSSI threshold: -90 dBm (79.8% visibility)
- Expected earning: 1.62M cycles/hour

**Expected Behavior:**
- Should earn ~2.43M cycles in 90 minutes
- Need 4.0M to unlock Tier 5 (shortfall!)
- **This is the first major grind wall**

**Test Cases:**
- [ ] Verify nearly all signals visible (80%)
- [ ] Verify discovery bonus reduced (~10%)
- [ ] Verify must spend significant time farming
- [ ] Measure actual time to unlock (target: 85-100 min)
- [ ] Verify Ghost requirement (50 Φ) achievable in same timeframe

**Pass Criteria:**
- Unlock Tier 5 in 85-100 minutes
- Accumulate 50 Ghosts before hitting 4M cycles
- Player perceives this as "getting harder but still achievable"

---

### Test 5: Ghost Economy (Tiers 5-8)

**Setup:**
- Track Ghost earnings across Tiers 5-8
- Expected rate: 195 Φ/hour

**Expected Behavior:**
- Tier 5: Need 50 Φ (~15 min farming)
- Tier 6: Need 200 Φ (~1 hour farming)
- Tier 7: Need 500 Φ (~2.5 hours farming)
- Tier 8: Need 1000 Φ (~5 hours farming)

**Test Cases:**
- [ ] Verify Uncommon devices: 5% ghost drop rate
- [ ] Verify Rare devices: 25% ghost drop rate
- [ ] Verify Epic devices: 100% drop rate (×2 ghosts)
- [ ] Verify Legendary devices: 100% drop rate (×5 ghosts)
- [ ] Measure actual Ghost/hour rate

**Pass Criteria:**
- Ghost earning rate within 150-250 Φ/hour
- Ghost requirements never block progression for >30 min
- Players actively hunt rare devices, not just farm commons

---

### Test 6: Late Game Progression (Tiers 6-8)

**Setup:**
- Start at Tier 6
- Full visibility (100%)
- Processor multipliers kick in (1.25× at T7, 1.5× at T8)

**Expected Behavior:**
- Tier 6 → 7: 90 min (15M → 50M cycles, need 500 Φ)
- Tier 7 → 8: 90 min (50M → 150M cycles, need 1000 Φ)
- Total Tiers 6-8: ~3 hours

**Test Cases:**
- [ ] Verify 1.25× speed boost at Tier 7
- [ ] Verify 1.5× speed boost at Tier 8
- [ ] Verify Ghost farming is main bottleneck
- [ ] Measure cumulative 5:30 → 8:00 (2.5 hours)

**Pass Criteria:**
- Tiers 6-8 take 2.5-3.5 hours total
- Ghost farming feels rewarding (rare device hunting)
- Processor boosts provide noticeable speedup

---

## Upgrade System Tests

### Test 7: Upgrade Cost Scaling

**Test Cases:**
- [ ] Tier 1 upgrades: Verify 154/462/1,385 cycle costs
- [ ] Tier 2 upgrades: Verify 1K/3K/9K cycle costs
- [ ] Tier 7 upgrades: Verify 1.54M/4.62M/13.8M cycle costs
- [ ] Verify 1:3:9 ratio holds for all tiers

**Pass Criteria:**
- Costs match calculated values (±5%)
- Players can afford ~60% of tier budget on upgrades
- ~40% of earnings saved for next tier unlock

---

### Test 8: Upgrade Effects

**Test Cases:**
- [ ] Antenna upgrades: Verify RSSI threshold improvement
- [ ] Processor upgrades: Verify scan speed increase
- [ ] Decoder upgrades: Verify cycle yield boost
- [ ] Verify effects stack additively within category

**Pass Criteria:**
- Each upgrade provides meaningful improvement (5-15%)
- All upgrades in one category ≈ 50-120% total boost
- Effects are noticeable in earning rate

---

## End-to-End Tests

### Test 9: Full 8-Hour Playthrough

**Setup:**
- Fresh game, Tier 1
- Run in simulated or real-world mode
- Track time to each tier unlock

**Expected Milestones:**
| Tier | Cumulative Time |
|------|-----------------|
| 2 | 0:30 |
| 3 | 1:15 |
| 4 | 2:30 |
| 5 | 4:00 |
| 6 | 5:30 |
| 7 | 7:00 |
| 8 | 8:00 |

**Test Cases:**
- [ ] Record actual time to each tier
- [ ] Measure variance from target (should be ±20%)
- [ ] Track player "feel" at each stage (subjective)

**Pass Criteria:**
- Total time: 7-9 hours (within 1 hour of 8-hour target)
- Early game feels fast (Tiers 1-3 in <90 min)
- Mid game feels steady (Tiers 4-5 in 2-3 hours)
- Late game feels grindy but achievable (Tiers 6-8 in 3-4 hours)

---

### Test 10: First Discovery Bonus Impact

**Setup:**
- Track first discovery rate over time
- Compare early vs. late game

**Expected Behavior:**
- Early game (0-1 hour): ~50% of signals are first discoveries
- Mid game (1-4 hours): ~20% of signals are first discoveries
- Late game (4-8 hours): ~5% of signals are first discoveries

**Test Cases:**
- [ ] Measure first discovery rate in fresh area (Tier 1)
- [ ] Measure first discovery rate after 4 hours
- [ ] Verify earning rate drops as discoveries decrease
- [ ] Verify this creates natural pacing curve

**Pass Criteria:**
- Discovery bonus provides ~18% income boost early game
- Discovery bonus fades to ~2% income boost late game
- Pacing feels natural (fast → medium → slow)

---

## Edge Cases & Stress Tests

### Test 11: Low Signal Environment

**Setup:**
- Simulate quiet area (3 sig/sec instead of 15 sig/sec)
- Expected earning: ~5× slower

**Test Cases:**
- [ ] Verify game is still playable (not impossibly slow)
- [ ] Verify Tier 1 → 2 still achievable in ~2.5 hours
- [ ] Verify full progression takes ~40 hours (5× slower)

**Pass Criteria:**
- Game scales proportionally to signal rate
- Still feels rewarding in low-signal areas (just slower)

---

### Test 12: High Signal Environment

**Setup:**
- Simulate very busy area (30 sig/sec instead of 15 sig/sec)
- Expected earning: ~2× faster

**Test Cases:**
- [ ] Verify game doesn't feel "too easy"
- [ ] Verify Tier 1 → 2 achievable in ~15 minutes
- [ ] Verify full progression takes ~4 hours (2× faster)

**Pass Criteria:**
- Game scales proportionally (2× signals = ~2× speed)
- Early tiers don't unlock too fast (<10 min)
- Ghosts still provide meaningful gating

---

### Test 13: No Rare Devices (Common Only)

**Setup:**
- Simulate environment with only common devices
- No Ghosts earned

**Test Cases:**
- [ ] Verify progression works up to Tier 4 (no Ghost requirement)
- [ ] Verify Tier 5+ is blocked (need 50 Ghosts)
- [ ] Verify error message or hint shown to player

**Pass Criteria:**
- Game clearly communicates Ghost requirement
- Player knows they need to find rare devices
- Tiers 1-4 fully playable with commons only

---

## Performance Tests

### Test 14: Memory Usage

**Test Cases:**
- [ ] Measure heap usage at each tier
- [ ] Verify no memory leaks over 8-hour session
- [ ] Verify NVS saves complete successfully

**Pass Criteria:**
- Peak heap usage < 50 KB
- No leaks detected
- Save/load works reliably

---

### Test 15: Battery Life

**Test Cases:**
- [ ] Measure battery drain rate during active play
- [ ] Measure battery drain during idle (screen off)
- [ ] Verify can play full 8-hour session on single charge

**Pass Criteria:**
- Active play: >8 hours on full charge
- Idle: <5% drain per hour
- No unexpected battery spikes

---

## Acceptance Criteria

For the progression system to be considered balanced and ready for release:

### Timing
- [ ] 90% of testers unlock all 8 tiers in 7-9 hours
- [ ] No tier takes >2 hours (except Tier 8 endgame)
- [ ] Early tiers feel fast (<45 min each)

### Earning Rates
- [ ] Actual earning rates within ±20% of calculated rates
- [ ] Visibility % matches RSSI distribution from real log
- [ ] First discovery bonus has measurable impact

### Ghost Economy
- [ ] Ghost earning rate: 150-250 Φ/hour
- [ ] Ghosts never block progression for >30 min
- [ ] Epic devices feel rewarding to find

### Upgrades
- [ ] All upgrades feel impactful (5-15% improvement)
- [ ] Can afford ~60% of tier budget on upgrades
- [ ] Upgrade costs scale smoothly (no sudden jumps)

### Player Experience
- [ ] Progression feels fair (not too easy, not too grindy)
- [ ] Late game provides challenge without frustration
- [ ] Reaching Tier 8 feels like an achievement

---

## Test Execution Plan

### Phase 1: Unit Tests (1 day)
- Test individual systems in isolation
- Validate constants and formulas
- Verify upgrade cost calculations

### Phase 2: Integration Tests (2 days)
- Test tier progression with simulated data
- Validate earning rates match predictions
- Test full playthrough at 10× speed

### Phase 3: Real-World Tests (1 week)
- 5 testers play 8-hour sessions
- Collect timing data for each tier
- Gather qualitative feedback

### Phase 4: Balance Adjustments (2 days)
- Analyze test data
- Adjust costs if needed (target ±20% variance)
- Re-test edge cases

### Phase 5: Final Validation (1 day)
- Confirm all acceptance criteria met
- Sign off on progression balance
- Merge to main branch

---

## Test Data Collection

For each test session, record:

```csv
tester_id,start_time,tier,unlock_time,cycles_earned,ghosts_earned,upgrades_purchased,notes
1,0:00,2,0:32,12450,0,"Antenna×2, Processor×1","Felt fast"
1,0:32,3,1:18,78200,3,"All maxed","Good pace"
...
```

## Success Metrics

| Metric | Target | Acceptable Range |
|--------|--------|------------------|
| Time to Tier 8 | 8 hours | 7-9 hours |
| Tier 1-3 time | 75 min | 60-90 min |
| Tier 4-5 time | 165 min | 140-190 min |
| Tier 6-8 time | 240 min | 200-280 min |
| Ghost earning rate | 195 Φ/hr | 150-250 Φ/hr |
| Cycle earning rate (T1) | 532K/hr | 425-640K/hr |
| Cycle earning rate (T8) | 2.8M/hr | 2.2-3.4M/hr |

---

## Bug Tracking Template

```
BUG #: [ID]
Severity: [Critical | High | Medium | Low]
Component: [Tier System | Upgrades | Ghost Drops | Earning Rate]
Description: [What went wrong]
Expected: [What should happen]
Actual: [What actually happened]
Steps to Reproduce:
  1.
  2.
  3.
Suggested Fix: [Optional]
```

---

For implementation details, see:
- `docs/SIGNAL_FARMER_PROGRESSION.md` (Full spec)
- `docs/SIGNAL_FARMER_CONSTANTS.h` (Constants)
- `docs/SIGNAL_FARMER_QUICK_REF.md` (Quick reference)
