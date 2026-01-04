# SIGNAL FARMER - Game Design Document

## Overview

An idle/incremental game where you build a signal intelligence operation by passively scanning BLE devices. Start as a scrappy hacker in an abandoned apartment, grow into a global surveillance network.

## Core Loop

```
Scan BLE → Earn CYCLES → Buy Upgrades → Scan Faster → Prestige → Repeat
```

---

## Progression Tiers (8 Locations)

Each tier is a different "screen" with its own visual theme and upgrades:

| Tier | Name | Theme | Unlock Cost |
|------|------|-------|-------------|
| 1 | **The Squat** | Abandoned apartment, stolen power, bare wires | Start |
| 2 | **The Node** | Server closet, multiple antennas | 10K Cycles |
| 3 | **The Subnet** | Warehouse, array of receivers | 100K Cycles |
| 4 | **The Mesh** | Industrial loft, coordinated network | 1M Cycles |
| 5 | **The Grid** | Underground facility, serious infrastructure | 10M Cycles |
| 6 | **The Nexus** | Repurposed telecom building | 100M Cycles + Prestige |
| 7 | **The Lattice** | Satellite uplink station | 1B Cycles + Prestige |
| 8 | **The Omninet** | Global network, total dominance | 10B Cycles + Prestige |

---

## Resource Types

| Resource | Source | Icon | Color | Use |
|----------|--------|------|-------|-----|
| **CYCLES** | Common signals (Apple, Samsung) | ⟳ | Cyan | Basic upgrades |
| **GHOSTS** | Unique/rare devices | Φ | Purple | Advanced upgrades |
| **EXPLOITS** | Devices with custom UUIDs | ⚠ | Red | Unlock capabilities |
| **CRED** | Prestige currency | ◆ | Gold | Permanent bonuses |

---

## BLE Device → Resource Mapping

### Signal Value by Device Type

```
┌─────────────────────────────────────────────────────────┐
│ COMMON (1-5 Cycles)                                     │
│   Apple Nearby (0x10)     → 2 Cycles                   │
│   Samsung Phone           → 3 Cycles                   │
│   Generic Unknown         → 1 Cycle                    │
├─────────────────────────────────────────────────────────┤
│ UNCOMMON (10-25 Cycles + chance for Ghost)             │
│   AirPods (type 0x07)     → 15 Cycles                  │
│   Named Device            → 20 Cycles                  │
│   Heart Rate Monitor      → 25 Cycles + 1 Ghost        │
├─────────────────────────────────────────────────────────┤
│ RARE (50-100 Cycles + Ghosts)                          │
│   Smart Home (FELLOW)     → 50 Cycles + 2 Ghosts       │
│   Custom Service UUID     → 75 Cycles + 3 Ghosts       │
│   AirTag/FindMy           → 60 Cycles + 2 Ghosts       │
├─────────────────────────────────────────────────────────┤
│ EPIC (200+ Cycles + Ghosts + Exploits)                 │
│   SHIELD (custom 0x3456)  → 200 Cycles + 5 Ghosts + 1 Exploit │
│   Medical Device          → 300 Cycles + 10 Ghosts     │
│   Aranet4 Sensor          → 250 Cycles + 8 Ghosts      │
├─────────────────────────────────────────────────────────┤
│ LEGENDARY (First discovery = ARTIFACT)                  │
│   First of any Epic type  → Permanent +5% bonus        │
│   Unknown Mfr + Custom UUID → +10% Ghost find rate     │
└─────────────────────────────────────────────────────────┘
```

### Rarity Distribution (from real 25K log data)

| Rarity | Frequency | Examples |
|--------|-----------|----------|
| Common | 50-60% | iPhones, Samsung phones, generic beacons |
| Uncommon | 25-30% | AirPods, smart watches, fitness bands |
| Rare | 10-15% | Smart home devices, AirTags, IPv6 devices |
| Epic | 3-7% | Custom UUID devices, sensors, SHIELD |
| Legendary | <2% | Medical devices, unknown protocols |

### RSSI Proximity Multipliers

| Signal Strength | Multiplier | Description |
|-----------------|------------|-------------|
| ≥ -40 dBm | 3.0x | "RIGHT NEXT TO IT!" |
| -50 dBm | 2.5x | Very close |
| -60 dBm | 2.0x | Close |
| -70 dBm | 1.5x | Nearby |
| -80 dBm | 1.0x | Normal |
| < -90 dBm | 0.5x | Weak signal |

---

## Upgrade System

### Upgrade Categories

Each tier has 4 upgrade categories:

1. **Antennas** - Increase scan range and signal strength
2. **Processing** - Increase scan speed and device handling
3. **Storage** - Increase capacity for tracking devices
4. **Passive** - Unlock automation and special abilities

### Tier 1: The Squat

**Antennas:**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| Coat Hanger Dipole | +10% range | 50 ⟳ | - |
| Pringles Cantenna | +25% range | 200 ⟳ | Coat Hanger Lv.3 |
| Rabbit Ears V2 | +50% range | 1000 ⟳ | Pringles Lv.3 |

**Processing:**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| Burner Phone SoC | +5% speed | 75 ⟳ | - |
| Raspberry Zero | +15% speed | 300 ⟳ | Burner Lv.2 |
| Jailbroken Tablet | +30% speed | 1500 ⟳ | Pi Zero Lv.3 |

**Storage:**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| SD Card Stack | +100 capacity | 40 ⟳ | - |
| Dead Phone Drives | +500 capacity | 150 ⟳ | SD Stack Lv.2 |
| Taped USB Hub | +2000 capacity | 800 ⟳ | Dead Phones Lv.3 |

**Passive (Ghost cost):**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| Borrowed Power | +10% offline gains | 5 Φ | - |
| Script Kiddie Toolkit | Auto-scan common | 10 Φ | Borrowed Power |

### Tier 2: The Node

**Antennas:**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| Yagi Array | +75% range | 2000 ⟳ | - |
| Helical Coil | +100% range | 5000 ⟳ | Yagi Lv.2 |
| Coffee Can Waveguide | +150% range | 15000 ⟳ | Helical Lv.3 |

**Processing:**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| Pi Cluster | +50% speed | 3000 ⟳ | - |
| Mining Rig Repurpose | +100% speed | 8000 ⟳ | Pi Cluster Lv.2 |
| Software Defined Radio | +200% speed | 25000 ⟳ | Mining Rig Lv.3 |

**Storage:**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| RAID Closet | +5000 capacity | 2500 ⟳ | - |
| Hot-Swap Bays | +15000 capacity | 7500 ⟳ | RAID Lv.2 |
| NAS Tower | +50000 capacity | 20000 ⟳ | Hot-Swap Lv.3 |

**Passive (Ghost cost):**
| Name | Effect | Cost | Prereq |
|------|--------|------|--------|
| Auto-Logger | Continuous scan | 25 Φ | - |
| Pattern Recognition | +20% rare find | 50 Φ | Auto-Logger |
| Dark Market Access | Sell dupes for ⟳ | 100 Φ | Pattern Recog |

---

## Screen Layouts (320×240)

### Main Screen
```
┌────────────────────────────────────────┐
│ THE SQUAT          ⟳12.4K   Φ23   ⚠2  │
├────────────────────────────────────────┤
│                                        │
│    ┌──────┐  SCANNING...              │
│    │ ))>  │  ████████░░ 73%           │
│    │ ))>  │                           │
│    └──────┘  +2.4⟳/sec                │
│                                        │
│  ┌─────────────────────────────────┐  │
│  │ ! AirPods detected   +15⟳      │  │
│  │   Samsung Phone      +3⟳       │  │
│  │   Unknown            +1⟳       │  │
│  └─────────────────────────────────┘  │
│                                        │
├────────────────────────────────────────┤
│ [UPGRADES] [STATS] [TIERS] [PRESTIGE] │
└────────────────────────────────────────┘
```

### Upgrade Screen
```
┌────────────────────────────────────────┐
│ ◀ UPGRADES              ⟳12.4K   Φ23  │
├────────────────────────────────────────┤
│                                        │
│  ANTENNAS                              │
│  ┌────────────────────────────────┐   │
│  │ ▣ Coat Hanger     Lv.3  [MAX] │   │
│  │ ▢ Pringles Can    Lv.1  [500⟳]│   │
│  │ ▢ Rabbit Ears     🔒 Lv.5 req │   │
│  └────────────────────────────────┘   │
│                                        │
│  PROCESSING                            │
│  ┌────────────────────────────────┐   │
│  │ ▣ Burner Phone    Lv.2  [150⟳]│   │
│  │ ▢ Raspberry Zero  🔒 Lv.3 req │   │
│  └────────────────────────────────┘   │
│                                        │
│  +25% range  +10% speed  Next: +15%   │
└────────────────────────────────────────┘
```

### Tier Selection Screen
```
┌────────────────────────────────────────┐
│ ◀ LOCATIONS                     ◆ 3   │
├────────────────────────────────────────┤
│                                        │
│  ▣ THE SQUAT        ████████ 100%     │
│    Abandoned apartment                 │
│                                        │
│  ▢ THE NODE         ████░░░░  52%     │
│    Server closet     [UNLOCK: 10K⟳]   │
│                                        │
│  🔒 THE SUBNET                         │
│    Warehouse         [100K⟳ + NODE]   │
│                                        │
│  🔒 THE MESH         [1M⟳ + SUBNET]   │
│  🔒 THE GRID         [10M⟳ + ◆1]      │
│  🔒 THE NEXUS        [100M⟳ + ◆3]     │
│                                        │
└────────────────────────────────────────┘
```

---

## Prestige System: "Going Dark"

### What Happens
- **Lose**: All Cycles, Ghosts, Exploits, Upgrades
- **Keep**: Artifacts, Discoveries, Statistics, CRED
- **Gain**: CRED based on total lifetime Cycles

### CRED Formula
```
cred_earned = floor(log10(total_cycles) - 5)²
```

| Total Cycles | CRED Earned |
|--------------|-------------|
| 1 Million | 1 ◆ |
| 10 Million | 4 ◆ |
| 100 Million | 9 ◆ |
| 1 Billion | 16 ◆ |

### CRED Upgrades (Permanent)
| Name | Cost | Effect |
|------|------|--------|
| Quick Start | 5 ◆ | Start with 1000 ⟳ |
| Signal Boost | 10 ◆ | +10% all earnings permanently |
| Ghost Hunter | 15 ◆ | +25% Ghost find rate |
| Exploit Master | 25 ◆ | +50% Exploit find rate |
| Tier Skip | 50 ◆ | Start at The Node |
| Auto-Scan | 100 ◆ | Background scanning always on |

---

## Idle Mechanics

### Offline Progression
```
offline_cycles = (cycles_per_sec × 0.5) × min(hours_away, 8)
```
- 50% of active rate while offline
- Caps at 8 hours
- Upgrades can increase to 75% rate and 24-hour cap

### Automation Unlocks
1. **Manual** → Must tap to scan (start)
2. **Auto-Scan** (1K ⟳) → Scans every 5 seconds
3. **Continuous** (10K ⟳) → Always scanning
4. **Smart Filter** (50K ⟳) → Prioritizes rare signals
5. **Background** (Prestige) → Scans with screen off

---

## Discovery Bonuses

### First Discovery
- First of any device type: **10x normal reward**
- First Epic device: **Artifact** (permanent bonus)

### Streak Bonuses
| Streak | Bonus |
|--------|-------|
| 3 new in 5 min | +50% Cycles |
| 5 new in 10 min | +100% Cycles, +50% Ghosts |
| 10 new in 15 min | SIGNAL FRENZY! +200% all |

### Diversity Bonus
- Every 5 unique manufacturers: +5% Cycles
- Every 10 unique service UUIDs: +5% Ghosts
- All rarities in 1 hour: +10% Exploits

---

## Visual Style

### Color Palette
```
Background:  #0a0e14  (Deep black)
Primary:     #00ff41  (Matrix green)
Secondary:   #00d4ff  (Cyan)
Rare:        #ff00ff  (Magenta)
Epic:        #ffd700  (Gold)
UI Chrome:   #1a1a2e  (Dark blue-gray)
```

### Animations
- **Scanning**: Wave pulses from antenna icon
- **Catch**: Flash + floating number popup (+15⟳)
- **Rare find**: Screen border glow + shake
- **Level up**: Progress bar fills + "UPGRADED!" text
- **Prestige**: Glitch effect, screen wipe

---

## Balancing Targets

Based on real 25K BLE log data:
- **~50 devices/hour** in busy area
- **~5 new uniques/hour**
- **~1 rare (Epic) per 2-3 hours**

Target progression:
| Milestone | Time (Active) |
|-----------|---------------|
| Tier 1 → 2 | ~2 hours |
| Tier 2 → 3 | ~6 hours |
| First Prestige | ~20 hours |
| Full completion | ~100+ hours |

---

## Technical Notes

### Data Persistence
- Save game state to NVS (non-volatile storage)
- Auto-save every 60 seconds and on tier/upgrade purchase
- Track: resources, upgrade levels, discoveries, statistics

### Memory Constraints
- ESP32-S3 has limited RAM
- Use static allocation for game state
- Tier data can be ROM (const) - only levels are dynamic
- Discovery tracking: bloom filter or hash set with limit

### BLE Integration
- Hook into existing fingerprint callback
- Calculate rewards based on device features
- Track unique devices via hash
- RSSI already available for proximity multiplier
