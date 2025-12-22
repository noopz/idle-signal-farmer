# BLE Pokedex - Design Document

A handheld device that passively scans for Bluetooth devices, fingerprints them, and catalogs them like a Pokedex.

## Core Concept

Every BLE device has a unique **fingerprint** based on what it broadcasts - manufacturer ID, service UUIDs, device name, etc. Even with randomized MAC addresses, these features create a stable identity.

**Each unique fingerprint = a "creature" you've discovered**

The Pokedex analogy:
- Walking around scanning = exploring
- Finding a new fingerprint = discovering a new entry
- The fingerprint hash = the "species ID"
- Rarity is based on how unique the device's features are

## Hardware

**Target Device:** Waveshare ESP32-S3-Touch-LCD-2.8

| Component | Spec |
|-----------|------|
| MCU | ESP32-S3R8 (dual-core, 240MHz) |
| Display | 2.8" 240x320 TFT (ST7789) |
| Touch | CST328 capacitive (5-point) |
| Audio | PCM5101 DAC + 8Ω 2W speaker |
| Storage | 16MB Flash, 8MB PSRAM, microSD |
| Connectivity | BLE 5.0, WiFi |
| Power | LiPo battery, USB-C charging |

## Fingerprinting Strategy

### Passive Data (No Connection Required)

We extract identifying features from BLE advertising data:

| Feature | Source | Stability |
|---------|--------|-----------|
| OUI Prefix | First 3 bytes of MAC | High (often preserved in random MACs) |
| Device Name | AD Type 0x09 | High |
| Manufacturer ID | AD Type 0xFF | Very High |
| Manufacturer Data | AD Type 0xFF payload | Very High |
| Service UUIDs | AD Types 0x02-0x07 | Very High |
| Appearance | AD Type 0x19 | High |
| TX Power | AD Type 0x0A | Medium |

### Fingerprint Hash

All stable features are combined and hashed (SHA-256, truncated to 64 bits) to create a unique identifier that persists even when MAC addresses change.

### Rarity Calculation

Rarity (1-5 stars) is based on fingerprint uniqueness:

| Rarity | Criteria |
|--------|----------|
| ★☆☆☆☆ Common | Basic fingerprint, major manufacturer |
| ★★☆☆☆ Uncommon | Has device name |
| ★★★☆☆ Rare | Unique manufacturer data, good confidence |
| ★★★★☆ Epic | Uncommon manufacturer, custom UUIDs |
| ★★★★★ Legendary | Very unique combination of features |

---

## BLE Data Access Levels

We use **passive scanning only** to remain stealthy and respect device privacy.

```
┌─────────────────────────────────────────────────────────────────┐
│                        NO CONNECTION                             │
│                      (Passive Scanning)                          │
├─────────────────────────────────────────────────────────────────┤
│  ✓ MAC address (often randomized)                               │
│  ✓ Device name (if broadcast)                                   │
│  ✓ Manufacturer data blob                                       │
│  ✓ Service UUIDs (advertised ones)                              │
│  ✓ TX power level                                               │
│  ✓ Appearance                                                   │
│  ✓ Advertising interval                                         │
│                                                                  │
│  This is what we do - 100% passive, device doesn't know         │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                    CONNECTION (No Pairing)                       │
├─────────────────────────────────────────────────────────────────┤
│  ✓ Full GATT service enumeration                                │
│  ✓ All characteristic UUIDs                                     │
│  ✓ Characteristic properties (read/write/notify)                │
│  ✓ Device Information Service (usually unprotected):            │
│      - Manufacturer Name                                        │
│      - Model Number                                             │
│      - Serial Number      <- sometimes protected                │
│      - Firmware Version                                         │
│      - Hardware Revision                                        │
│  ✓ Any characteristic without security flag                     │
│                                                                  │
│  NOT IMPLEMENTED - Device knows you connected                   │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                    PAIRING REQUIRED                              │
├─────────────────────────────────────────────────────────────────┤
│  ✗ Protected characteristics (health data, etc.)                │
│  ✗ Characteristics requiring encryption                         │
│  ✗ Characteristics requiring authentication                     │
│                                                                  │
│  NOT IMPLEMENTED - Too intrusive                                │
└─────────────────────────────────────────────────────────────────┘
```

### Why Passive Only?

| Consideration | Passive | Active (Connect) |
|---------------|---------|------------------|
| Stealth | Device has no idea | Device logs connection |
| Battery | Low power | Higher power |
| Speed | Instant | 1-2 sec per device |
| Data richness | Medium | High |
| Ethics | Non-intrusive | Borderline |

For a Pokedex-style collector, passive scanning provides enough data for good fingerprints while remaining completely invisible to the devices being scanned.

---

## User Interface

### Display Specifications

- Resolution: 240 x 320 pixels (portrait)
- Touch: 5-point capacitive
- Color: 262K colors (RGB565)

### Screen: Main List View

```
┌─────────────────────────────────────┐
│          MAIN LIST VIEW             │
│            240 x 320                │
├─────────────────────────────────────┤
│ ┌─────────────────────────────────┐ │
│ │ BLE POKEDEX          ◉ 047     │ │  <- Header: title + count
│ └─────────────────────────────────┘ │
│ ┌─────────────────────────────────┐ │
│ │ #001 ★★★☆☆                     │ │  <- Entry: ID, rarity stars
│ │ AirPods Pro                     │ │  <- Name (device or generated)
│ │ Apple · Earbuds        -42 dBm │ │  <- Manufacturer · Type · Signal
│ └─────────────────────────────────┘ │
│ ┌─────────────────────────────────┐ │
│ │ #002 ★☆☆☆☆                     │ │
│ │ Galaxy Watch4                   │ │
│ │ Samsung · Watch        -67 dBm │ │
│ └─────────────────────────────────┘ │
│ ┌─────────────────────────────────┐ │
│ │ #003 ★★★★☆                     │ │
│ │ Pixelmon-847                    │ │  <- Generated name (no broadcast)
│ │ Unknown · BLE Device   -71 dBm │ │
│ └─────────────────────────────────┘ │
│ ┌─────────────────────────────────┐ │
│ │ #004 ★★☆☆☆                     │ │
│ │ Tile Pro                        │ │
│ │ Tile · Tracker         -55 dBm │ │
│ └─────────────────────────────────┘ │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │ ▲ SCANNING...    [STATS] [SORT]│ │  <- Footer: status + buttons
│ └─────────────────────────────────┘ │
└─────────────────────────────────────┘
```

### Screen: Detail View

```
┌─────────────────────────────────────┐
│          DETAIL VIEW                │
│      (tap on entry to open)         │
├─────────────────────────────────────┤
│ ┌─────────────────────────────────┐ │
│ │  [<]    #001 DETAILS            │ │  <- Back button + title
│ └─────────────────────────────────┘ │
│                                     │
│ ┌───────────┐  AirPods Pro         │  <- Icon + Name
│ │           │  ★★★☆☆ RARE          │  <- Rarity
│ │   ┌───┐   │                      │
│ │   │ ◉ │   │  ───────────────     │
│ │   └─┬─┘   │  Type: Earbuds       │
│ │    ╱ ╲    │  Maker: Apple        │
│ │   ╱   ╲   │  ID: 0x004C          │
│ └───────────┘                      │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │ FINGERPRINT                     │ │
│ │ 7A 3F 01 C8 9B 2E 44 F1        │ │  <- Hash as hex
│ └─────────────────────────────────┘ │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │ STATS                           │ │
│ │ First seen:  2024-01-15 14:32   │ │
│ │ Last seen:   2024-01-15 15:01   │ │
│ │ Sightings:   12                 │ │
│ │ Best signal: -42 dBm (close!)   │ │
│ └─────────────────────────────────┘ │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │ SERVICES                        │ │
│ │ • Battery Service               │ │
│ │ • Audio Sink                    │ │
│ │ • Vendor: 0xFE2C               │ │
│ └─────────────────────────────────┘ │
└─────────────────────────────────────┘
```

### Screen: Stats View

```
┌─────────────────────────────────────┐
│           STATS VIEW                │
├─────────────────────────────────────┤
│ ┌─────────────────────────────────┐ │
│ │  [<]    COLLECTION STATS        │ │
│ └─────────────────────────────────┘ │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │     ╔═══════════════════╗       │ │
│ │     ║   47 COLLECTED    ║       │ │  <- Big number
│ │     ╚═══════════════════╝       │ │
│ └─────────────────────────────────┘ │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │ BY RARITY                       │ │
│ │ ★☆☆☆☆ Common     ████████░░ 23 │ │
│ │ ★★☆☆☆ Uncommon   ████░░░░░░ 12 │ │
│ │ ★★★☆☆ Rare       ██░░░░░░░░  7 │ │
│ │ ★★★★☆ Epic       █░░░░░░░░░  4 │ │
│ │ ★★★★★ Legendary  ░░░░░░░░░░  1 │ │
│ └─────────────────────────────────┘ │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │ BY MANUFACTURER                 │ │
│ │ Apple            ████████░░ 18 │ │
│ │ Samsung          ████░░░░░░  9 │ │
│ │ Unknown          ███░░░░░░░  8 │ │
│ │ Google           ██░░░░░░░░  5 │ │
│ │ Others           ███░░░░░░░  7 │ │
│ └─────────────────────────────────┘ │
│                                     │
│ ┌─────────────────────────────────┐ │
│ │ SESSION                         │ │
│ │ Scan time:     01:23:45         │ │
│ │ Advertisements: 4,521           │ │
│ │ New this session: 12            │ │
│ └─────────────────────────────────┘ │
└─────────────────────────────────────┘
```

### Screen: Catch Stack

When new devices are discovered, they queue up as a stack of cards. Users can tap through them one by one or dismiss all.

```
┌─────────────────────────────────────┐
│       CATCH STACK (12 NEW)          │
├─────────────────────────────────────┤
│                                     │
│  ┌─────────────────────────────────┐│
│  │░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░││ <- Visual stack behind
│  └─────────────────────────────────┘│
│   ┌────────────────────────────────┐│
│   │░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░││
│   └────────────────────────────────┘│
│    ┌───────────────────────────────┐│
│    │                               ││
│    │   ╔═══════════════════════╗   ││
│    │   ║  NEW ENTRY! (1 of 12) ║   ││  <- Counter shows position
│    │   ╚═══════════════════════╝   ││
│    │                               ││
│    │       ┌───────────┐           ││
│    │       │   ◉   ◉   │           ││
│    │       │    ___    │           ││
│    │       └───────────┘           ││
│    │                               ││
│    │       #048                    ││
│    │       Fitbit Charge 5         ││
│    │       Fitbit · Fitness Band   ││
│    │                               ││
│    │       ★★☆☆☆ UNCOMMON          ││
│    │                               ││
│    │  ┌─────────┐    ┌──────────┐  ││
│    │  │  NEXT → │    │ SKIP ALL │  ││  <- Two clear actions
│    │  └─────────┘    └──────────┘  ││
│    │                               ││
│    └───────────────────────────────┘│
│                                     │
└─────────────────────────────────────┘
```

### Screen: Last Card in Stack

```
┌─────────────────────────────────────┐
│     LAST CARD IN STACK (12 of 12)   │
├─────────────────────────────────────┤
│                                     │
│    ┌───────────────────────────────┐│
│    │                               ││
│    │   ╔═══════════════════════╗   ││
│    │   ║ NEW ENTRY! (12 of 12) ║   ││
│    │   ╚═══════════════════════╝   ││
│    │                               ││
│    │       ┌───────────┐           ││
│    │       │   ♦   ♦   │           ││
│    │       │    ═══    │           ││
│    │       └───────────┘           ││
│    │                               ││
│    │       #059                    ││
│    │       Wavepulse-221           ││  <- Generated name
│    │       Unknown · BLE Device    ││
│    │                               ││
│    │       ★★★★★ LEGENDARY         ││  <- Rare find!
│    │                               ││
│    │  ┌─────────────────────────┐  ││
│    │  │         DONE ✓          │  ││  <- Last card shows DONE
│    │  └─────────────────────────┘  ││
│    │                               ││
│    └───────────────────────────────┘│
│                                     │
└─────────────────────────────────────┘
```

### Screen: Batched Notification (Alternative)

For very busy areas, a less intrusive notification:

```
┌─────────────────────────────────────┐
│     BATCHED NOTIFICATION (QUIET)    │
│   (alternative for very busy areas) │
├─────────────────────────────────────┤
│ ┌─────────────────────────────────┐ │
│ │ BLE POKEDEX          ◉ 047     │ │
│ └─────────────────────────────────┘ │
│ ┌─────────────────────────────────┐ │
│ │ #001 ★★★☆☆                     │ │
│ │ AirPods Pro                     │ │
│ │ Apple · Earbuds        -42 dBm │ │
│ └─────────────────────────────────┘ │
│ ┌─────────────────────────────────┐ │
│ │ #002 ★☆☆☆☆                     │ │
│ │ Galaxy Watch4                   │ │
│ │ Samsung · Watch        -67 dBm │ │
│ └───────────────────────────────┬─┘ │
│                                 │   │
│ ┌───────────────────────────────┴─┐ │
│ │  ╔═════════════════════════════╗│ │  <- Toast-style banner
│ │  ║  +12 NEW  ·  TAP TO REVIEW  ║│ │     at bottom
│ │  ╚═════════════════════════════╝│ │
│ └─────────────────────────────────┘ │
└─────────────────────────────────────┘
```

---

## Screen Flow

```
                    ┌──────────┐
                    │  SPLASH  │
                    │  SCREEN  │
                    └────┬─────┘
                         │ (2 sec)
                         ▼
    ┌────────────────────────────────────┐
    │                                    │
    │  ┌──────────┐      ┌───────────┐   │
    │  │  STATS   │◄────►│   LIST    │   │  <- Main navigation
    │  │  VIEW    │      │   VIEW    │   │     (swipe or buttons)
    │  └──────────┘      └─────┬─────┘   │
    │                          │         │
    │                     (tap entry)    │
    │                          │         │
    │                          ▼         │
    │                    ┌───────────┐   │
    │                    │  DETAIL   │   │
    │                    │   VIEW    │   │
    │                    └───────────┘   │
    │                                    │
    └────────────────────────────────────┘
              │
              │ (new device found)
              ▼
        ┌───────────┐
        │   CATCH   │  <- Overlay, auto-dismiss or tap
        │   STACK   │
        └───────────┘
```

---

## Catch Queue System

When walking into a busy area, many devices may be discovered simultaneously. The catch queue manages this gracefully.

### Interaction Flow

```
                New devices discovered
                         │
                         ▼
              ┌─────────────────────┐
              │ Add to catch queue  │
              │ (FIFO stack)        │
              └──────────┬──────────┘
                         │
           ┌─────────────┴─────────────┐
           │                           │
           ▼                           ▼
   ┌───────────────┐          ┌───────────────┐
   │ Queue empty?  │──Yes────►│ Show list     │
   │               │          │ view normally │
   └───────┬───────┘          └───────────────┘
           │No
           ▼
   ┌───────────────┐
   │ Show top card │◄─────────────────┐
   │ "1 of N"      │                  │
   └───────┬───────┘                  │
           │                          │
     ┌─────┴─────┐                    │
     ▼           ▼                    │
┌────────┐  ┌──────────┐              │
│ NEXT → │  │ SKIP ALL │              │
└───┬────┘  └────┬─────┘              │
    │            │                    │
    │            ▼                    │
    │     ┌─────────────┐             │
    │     │ Clear queue │             │
    │     │ Return to   │             │
    │     │ list view   │             │
    │     └─────────────┘             │
    │                                 │
    ▼                                 │
┌──────────────┐                      │
│ Pop from     │                      │
│ queue        │                      │
└──────┬───────┘                      │
       │                              │
       ▼                              │
┌──────────────┐                      │
│ More in      │──Yes─────────────────┘
│ queue?       │
└──────┬───────┘
       │No
       ▼
┌──────────────┐
│ Show "DONE"  │
│ button       │
└──────┬───────┘
       │
       ▼
┌──────────────┐
│ Return to    │
│ list view    │
└──────────────┘
```

### Data Structure

```c
#define CATCH_QUEUE_SIZE 64

typedef struct {
    device_fingerprint_t entries[CATCH_QUEUE_SIZE];
    uint8_t head;       // Next to show
    uint8_t tail;       // Next write position
    uint8_t count;      // How many pending
} catch_queue_t;

// Operations
void catch_queue_push(const device_fingerprint_t *fp);
const device_fingerprint_t* catch_queue_peek(void);  // Current card
void catch_queue_pop(void);   // Next card
void catch_queue_clear(void); // Skip all
uint8_t catch_queue_count(void);
```

---

## Pokedex Entry Data

Each collected device stores:

| Field | Type | Description |
|-------|------|-------------|
| hash | uint8_t[8] | Unique fingerprint ID |
| name | char[32] | Device name or generated |
| type | char[24] | Device type (Phone, Watch, etc.) |
| manufacturer | char[24] | Company name |
| appearance | uint16_t | BLE appearance value |
| manufacturer_id | uint16_t | Company ID |
| first_seen | int64_t | Discovery timestamp |
| last_seen | int64_t | Most recent sighting |
| rssi_best | int8_t | Closest signal strength |
| sightings | uint16_t | Total times seen |
| confidence | uint8_t | Fingerprint confidence 0-100 |
| rarity | uint8_t | Calculated rarity 1-5 |

### Generated Names

For devices that don't broadcast a name, we generate one from the fingerprint hash:

```
Prefix + Suffix + Number

Prefixes: Byte, Bit, Ping, Sig, Freq, Wave, Pulse, Spark,
          Flux, Node, Link, Sync, Beam, Echo, Blip, Zap

Suffixes: mon, bit, wave, pulse, node, link, spark, byte,
          flux, beam, ping, zap, volt, amp, ohm, watt

Examples: Bytemon-042, Sparkwave-847, Fluxbeam-221
```

---

## Audio Feedback

Sound effects vary by rarity to make discoveries feel rewarding:

| Rarity | Sound |
|--------|-------|
| Common | Simple beep |
| Uncommon | Two ascending notes |
| Rare | Three-note arpeggio |
| Epic | Short fanfare (C-E-G-C) |
| Legendary | Full fanfare with harmony |

---

## Known Manufacturers

The fingerprint engine recognizes common manufacturer IDs:

| ID | Manufacturer |
|----|--------------|
| 0x004C | Apple |
| 0x0006 | Microsoft |
| 0x00E0 | Google |
| 0x0075 | Samsung |
| 0x001D | Qualcomm |
| 0x0087 | Garmin |
| 0x0157 | Huawei |
| 0x00D2 | Bose |
| 0x038F | Xiaomi |
| 0x0310 | Fitbit |
| 0x0499 | Ruuvi |
| 0x0059 | Nordic Semiconductor |
| 0x0046 | Sony |

---

## Device Type Detection

Types are inferred from BLE appearance values and service UUIDs:

| Source | Examples |
|--------|----------|
| Appearance 0x00C0 | Watch |
| Appearance 0x03C1 | Keyboard |
| Appearance 0x03C2 | Mouse |
| UUID 0x180D | Heart Rate Monitor |
| UUID 0x1812 | HID Device |
| UUID 0xFE9F | Google Fast Pair |
| Apple 0x07 | AirPods |
| Apple 0x12 | FindMy |

---

## Future Considerations

Features intentionally not implemented yet:

1. **Active Probing** - Connect to devices for richer data
2. **Location Tagging** - GPS coordinates for discoveries
3. **Export/Sharing** - Share collection with others
4. **Achievements** - Gamification (collect 10 Apple devices, etc.)
5. **Creature Portraits** - Procedurally generated icons from hash
