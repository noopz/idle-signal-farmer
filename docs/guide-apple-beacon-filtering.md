# Apple Beacon Filtering Guide

## Overview: Why Apple Devices Flood BLE Scans

Apple devices are extremely active on the Bluetooth Low Energy spectrum, broadcasting multiple types of beacons constantly:

- **Continuity Services**: Handoff, Universal Clipboard, AirDrop, AirPlay, Nearby Info
- **FindMy Network**: AirTags, FindMy-enabled accessories, Lost Mode devices
- **iBeacon**: Location-based services and proximity marketing
- **Nearby Devices**: Apple Watch pairing, iPhone unlocking, etc.

A single iPhone can broadcast 10+ different advertisement packets per second, and in an urban environment you might see 50-100+ Apple beacons simultaneously. This creates significant noise when trying to scan for specific BLE devices like gaming peripherals, IoT devices, or custom hardware.

**The Problem**: Without filtering, your BLE scanner will be overwhelmed with Apple traffic, making it difficult to:
- Identify real devices you care about
- Process advertisements efficiently
- Maintain scan performance
- Parse meaningful device data

**The Solution**: Implement intelligent filtering to distinguish between Apple beacons (noise) and actual connectable devices (signal).

---

## Apple Company ID

All Apple BLE advertisements use the standardized Bluetooth Company Identifier:

```c
#define APPLE_COMPANY_ID 0x004C  // Little-endian: 0x4C, 0x00
```

Apple manufacturer data appears in the advertisement as an AD Structure:

```
[Length] [Type: 0xFF] [Company ID: 0x4C 0x00] [Apple-specific payload...]
```

**Key Points**:
- Company ID is always **0x004C** (76 decimal)
- Transmitted in **little-endian** format: `0x4C 0x00`
- The first byte after Company ID indicates the Apple service type
- Not all 0x004C advertisements are beacons - some are legitimate Apple accessories

---

## Continuity Protocol

Apple's Continuity protocol enables seamless integration between Apple devices. The manufacturer data structure:

```
[Length] [0xFF] [0x4C 0x00] [Type] [Length] [Flags] [Payload...]
```

### Common Continuity Types

| Type | Service | Description |
|------|---------|-------------|
| 0x01 | iBeacon | Proximity beacon (see iBeacon section) |
| 0x02 | AirPrint | Printer discovery |
| 0x03 | AirPlay Target | AirPlay receiver |
| 0x04 | AirPlay Source | AirPlay sender |
| 0x05 | Handoff | Activity handoff between devices |
| 0x06 | Tethering Target | Hotspot advertising |
| 0x07 | Tethering Source | Hotspot connection |
| 0x08 | Nearby Action | Quick actions (AirPods pairing, etc.) |
| 0x09 | Nearby Info | Device proximity information |
| 0x0A | FindMy | FindMy network (see FindMy section) |
| 0x0B | Unknown | Various purposes |
| 0x0C | Handoff (v2) | Enhanced Handoff protocol |
| 0x0D | AirDrop | File transfer service |
| 0x10 | Proximity Pairing | AirPods, HomePod pairing |
| 0x12 | Hey Siri | Voice assistant activation |

### Detection Pattern

```c
bool is_continuity_beacon(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        uint8_t ad_type = adv_data[i + 1];

        // Check for manufacturer data (0xFF)
        if (ad_type == 0xFF && ad_length >= 3) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];

            if (company_id == 0x004C) {
                // This is Apple manufacturer data
                if (ad_length >= 4) {
                    uint8_t continuity_type = adv_data[i + 4];

                    // Check if it's a known Continuity type
                    if (continuity_type >= 0x02 && continuity_type <= 0x12) {
                        return true;
                    }
                }
            }
        }

        i += ad_length;
    }

    return false;
}
```

### Handoff Detection

Handoff advertisements are extremely common. They contain encrypted activity data:

```c
bool is_handoff_beacon(const uint8_t *adv_data, uint8_t length) {
    // Look for Apple manufacturer data with type 0x05 or 0x0C
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        if (adv_data[i + 1] == 0xFF && ad_length >= 4) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];
            if (company_id == 0x004C) {
                uint8_t type = adv_data[i + 4];
                if (type == 0x05 || type == 0x0C) {
                    return true;
                }
            }
        }
        i += ad_length;
    }
    return false;
}
```

### AirDrop Detection

AirDrop (type 0x0D) is used for peer-to-peer file transfers:

```c
bool is_airdrop_beacon(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        if (adv_data[i + 1] == 0xFF && ad_length >= 4) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];
            if (company_id == 0x004C && adv_data[i + 4] == 0x0D) {
                return true;
            }
        }
        i += ad_length;
    }
    return false;
}
```

---

## FindMy Beacons

Apple's FindMy network allows devices to be located using nearby Apple devices as relays. This includes:
- AirTags
- FindMy-enabled accessories (Chipolo, Belkin, etc.)
- Lost Mode iPhones/iPads/Macs

### FindMy Advertisement Structure

```
[Length: 0x1E] [Type: 0xFF] [Company: 0x4C 0x00] [Type: 0x12] [Length: 0x19]
[Status: 1 byte] [Public Key: 28 bytes] [First 2 bytes of Hint]
```

**Key Characteristics**:
- Continuity type: **0x12** (sometimes 0x07 for older devices)
- Length is typically **0x1E** (30 bytes)
- Contains a rotating public key (28 bytes)
- Broadcasts every 2 seconds
- Uses random MAC addresses that rotate
- Not connectable (non-connectable undirected advertising)

### FindMy Detection

```c
bool is_findmy_beacon(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        if (adv_data[i + 1] == 0xFF && ad_length >= 4) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];

            if (company_id == 0x004C) {
                uint8_t type = adv_data[i + 4];

                // FindMy uses type 0x12, length typically 0x19 (25)
                if (type == 0x12 && ad_length >= 25) {
                    return true;
                }
            }
        }
        i += ad_length;
    }
    return false;
}
```

### Rotating Keys

FindMy devices use **rotating public keys** for privacy:
- Keys rotate every 15 minutes by default
- Each key is part of a key pair
- The private key is stored on the owner's Apple ID account
- Location reports are encrypted with the public key

This makes it impossible to track a specific FindMy device over time without owning it.

---

## iBeacon Format

iBeacon is Apple's proximity beacon standard, widely used for:
- Indoor navigation
- Retail proximity marketing
- Museum guides
- Event check-ins

### iBeacon Advertisement Structure

```
[Length: 0x1A] [Type: 0xFF] [Company: 0x4C 0x00] [Type: 0x02] [Data Length: 0x15]
[UUID: 16 bytes] [Major: 2 bytes] [Minor: 2 bytes] [TX Power: 1 byte]
```

**Components**:
- **UUID** (16 bytes): Application/organization identifier
- **Major** (2 bytes): Group identifier (e.g., store location)
- **Minor** (2 bytes): Individual beacon identifier (e.g., department)
- **TX Power** (1 byte): Calibrated RSSI at 1 meter (for distance calculation)

### iBeacon Detection

```c
typedef struct {
    uint8_t uuid[16];
    uint16_t major;
    uint16_t minor;
    int8_t tx_power;
} ibeacon_data_t;

bool parse_ibeacon(const uint8_t *adv_data, uint8_t length, ibeacon_data_t *beacon) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        // iBeacon structure: length=0x1A, type=0xFF
        if (ad_length == 0x1A && adv_data[i + 1] == 0xFF) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];

            if (company_id == 0x004C && adv_data[i + 4] == 0x02) {
                // Verify data length (0x15 = 21 bytes)
                if (adv_data[i + 5] == 0x15) {
                    // Extract iBeacon data
                    memcpy(beacon->uuid, &adv_data[i + 6], 16);
                    beacon->major = (adv_data[i + 22] << 8) | adv_data[i + 23];
                    beacon->minor = (adv_data[i + 24] << 8) | adv_data[i + 25];
                    beacon->tx_power = (int8_t)adv_data[i + 26];
                    return true;
                }
            }
        }
        i += ad_length;
    }
    return false;
}
```

### Distance Calculation

```c
float calculate_distance(int rssi, int8_t tx_power) {
    if (rssi == 0) {
        return -1.0; // Invalid
    }

    float ratio = rssi * 1.0 / tx_power;
    if (ratio < 1.0) {
        return pow(ratio, 10);
    } else {
        return (0.89976) * pow(ratio, 7.7095) + 0.111;
    }
}
```

---

## Connectable vs Non-connectable

One of the most effective filtering strategies is to check the **advertisement type**:

### Advertisement Types (from BLE spec)

```c
#define BLE_HCI_ADV_RPT_EVTYPE_ADV_IND          0x00  // Connectable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_DIR_IND          0x01  // Connectable directed
#define BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND         0x02  // Scannable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND      0x03  // Non-connectable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP         0x04  // Scan response
```

**Apple Beacon Characteristics**:
- **FindMy beacons**: `NONCONN_IND` (0x03) - not connectable
- **Handoff/Continuity**: Often `NONCONN_IND` (0x03)
- **iBeacon**: `NONCONN_IND` (0x03) or `ADV_IND` (0x00)
- **AirDrop**: `ADV_IND` (0x00) - connectable when active

**Real Devices**:
- Game controllers: `ADV_IND` (0x00) - connectable
- Fitness trackers: `ADV_IND` (0x00) - connectable
- Headphones: `ADV_IND` (0x00) - connectable

### Filtering by Connectivity

```c
bool is_connectable_device(uint8_t event_type) {
    return (event_type == BLE_HCI_ADV_RPT_EVTYPE_ADV_IND ||
            event_type == BLE_HCI_ADV_RPT_EVTYPE_DIR_IND);
}

// ESP-IDF NimBLE example
static int gap_event_handler(struct ble_gap_event *event, void *arg) {
    if (event->type == BLE_GAP_EVENT_DISC) {
        // Filter out non-connectable advertisements
        if (event->disc.event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
            event->disc.event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
            return 0; // Ignore beacons
        }

        // Process connectable devices
        // ...
    }
    return 0;
}
```

**Note**: This filter removes most Apple beacons but may also filter out legitimate beacon-based devices. Use in combination with other filters.

---

## MAC Address Rotation

Apple implements aggressive MAC address randomization for privacy:

### Random Address Characteristics

BLE addresses have two types:
1. **Public Address**: Permanent, globally unique (assigned by manufacturer)
2. **Random Address**: Temporary, changes periodically

Random addresses are further divided:
- **Static Random**: Doesn't change during device lifetime
- **Private Resolvable**: Changes periodically, resolvable with IRK (bonded devices)
- **Private Non-resolvable**: Changes periodically, not resolvable

### Identifying Random Addresses

```c
bool is_random_address(const ble_addr_t *addr) {
    // Two most significant bits of first byte indicate address type
    // 0b11xxxxxx = Static Random or Private Random
    return (addr->val[5] & 0xC0) == 0xC0;
}

bool is_resolvable_private_address(const ble_addr_t *addr) {
    // 0b01xxxxxx = Resolvable Private Address
    return (addr->val[5] & 0xC0) == 0x40;
}

bool is_non_resolvable_private_address(const ble_addr_t *addr) {
    // 0b00xxxxxx = Non-resolvable Private Address
    return (addr->val[5] & 0xC0) == 0x00;
}
```

### Apple's Rotation Pattern

- **FindMy**: MAC rotates every ~15 minutes
- **Continuity**: MAC rotates periodically (varies by service)
- **iBeacon**: Usually static (unless privacy-enhanced)

### Filtering Strategy

```c
// Track devices with stable addresses (likely real peripherals)
typedef struct {
    ble_addr_t addr;
    time_t first_seen;
    time_t last_seen;
    uint8_t adv_count;
} tracked_device_t;

bool should_track_device(const ble_addr_t *addr, bool has_local_name) {
    // Real devices often:
    // 1. Use public addresses
    // 2. Advertise device names
    // 3. Appear consistently over time

    if (!is_random_address(addr)) {
        // Public address - likely a real device
        return true;
    }

    if (has_local_name) {
        // Advertises name - likely a real device
        return true;
    }

    // Random address with no name - likely Apple beacon
    return false;
}
```

---

## Filtering Strategies

### Strategy 1: Whitelist by Advertisement Type

**Best for**: General device discovery

```c
bool should_process_advertisement(const struct ble_gap_disc_desc *disc) {
    // Only process connectable advertisements
    if (disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
        disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
        return false;
    }
    return true;
}
```

**Pros**: Simple, removes most beacons
**Cons**: May miss some Apple accessories that use beacons

---

### Strategy 2: Blacklist Apple Company ID

**Best for**: When you want to see all non-Apple devices

```c
bool is_apple_device(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        if (adv_data[i + 1] == 0xFF && ad_length >= 3) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];
            if (company_id == 0x004C) {
                return true;
            }
        }
        i += ad_length;
    }
    return false;
}

bool should_process_advertisement(const struct ble_gap_disc_desc *disc) {
    if (is_apple_device(disc->data, disc->length_data)) {
        return false; // Skip all Apple devices
    }
    return true;
}
```

**Pros**: Removes all Apple noise
**Cons**: Also removes legitimate Apple accessories (Magic Mouse, Keyboard, etc.)

---

### Strategy 3: Smart Filter (Recommended)

**Best for**: Production applications

```c
bool is_apple_beacon(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        if (adv_data[i + 1] == 0xFF && ad_length >= 4) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];

            if (company_id == 0x004C) {
                uint8_t continuity_type = adv_data[i + 4];

                // Filter known beacon types
                if (continuity_type == 0x02 ||  // iBeacon
                    continuity_type == 0x05 ||  // Handoff
                    continuity_type == 0x07 ||  // Tethering
                    continuity_type == 0x08 ||  // Nearby Action
                    continuity_type == 0x09 ||  // Nearby Info
                    continuity_type == 0x0A ||  // FindMy
                    continuity_type == 0x0C ||  // Handoff v2
                    continuity_type == 0x0D ||  // AirDrop (when not active)
                    continuity_type == 0x10 ||  // Proximity Pairing
                    continuity_type == 0x12) {  // FindMy (newer)
                    return true;
                }
            }
        }
        i += ad_length;
    }
    return false;
}

bool has_device_name(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        uint8_t ad_type = adv_data[i + 1];

        // 0x08 = Shortened Local Name, 0x09 = Complete Local Name
        if (ad_type == 0x08 || ad_type == 0x09) {
            return true;
        }
        i += ad_length;
    }
    return false;
}

bool should_process_advertisement(const struct ble_gap_disc_desc *disc) {
    // Filter 1: Remove non-connectable advertisements (removes most beacons)
    if (disc->event_type == BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND) {
        return false;
    }

    // Filter 2: Remove known Apple beacon types
    if (is_apple_beacon(disc->data, disc->length_data)) {
        return false;
    }

    // Filter 3: Prefer devices with names (real peripherals usually advertise names)
    bool has_name = has_device_name(disc->data, disc->length_data);

    // Filter 4: Random address + no name = likely beacon
    if (is_random_address(&disc->addr) && !has_name) {
        return false;
    }

    return true;
}
```

**Pros**: Balanced filtering, catches real devices while removing beacons
**Cons**: More complex, requires maintenance as Apple adds new beacon types

---

### Strategy 4: RSSI-based Filtering

**Best for**: Proximity-aware applications

```c
#define MIN_RSSI_THRESHOLD -80  // Adjust based on your use case

bool should_process_advertisement(const struct ble_gap_disc_desc *disc) {
    // Apply other filters first
    if (is_apple_beacon(disc->data, disc->length_data)) {
        return false;
    }

    // Only process devices within reasonable range
    if (disc->rssi < MIN_RSSI_THRESHOLD) {
        return false;
    }

    return true;
}
```

---

## Identifying Real Apple Devices

Not all Apple advertisements are beacons. Legitimate Apple accessories you might want to connect to:

### Real Apple Peripherals

| Device | Characteristics |
|--------|----------------|
| Magic Mouse | Connectable, public address, advertises name "Magic Mouse" |
| Magic Keyboard | Connectable, public address, advertises name "Magic Keyboard" |
| Magic Trackpad | Connectable, public address, advertises name "Magic Trackpad" |
| AirPods | Connectable when in pairing mode, proximity pairing beacon otherwise |
| Beats Headphones | Connectable, advertises name |
| HomePod mini | Connectable for setup, uses AirPlay beacons |

### Detection Pattern

```c
typedef struct {
    const char *name_prefix;
    bool is_peripheral;
} apple_device_info_t;

const apple_device_info_t known_apple_devices[] = {
    {"Magic Mouse", true},
    {"Magic Keyboard", true},
    {"Magic Trackpad", true},
    {"AirPods", true},
    {"Beats", true},
    {NULL, false}
};

bool is_real_apple_peripheral(const uint8_t *adv_data, uint8_t length) {
    char device_name[32] = {0};

    // Extract device name
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        uint8_t ad_type = adv_data[i + 1];
        if (ad_type == 0x08 || ad_type == 0x09) {
            uint8_t name_len = ad_length - 1;
            if (name_len > 31) name_len = 31;
            memcpy(device_name, &adv_data[i + 2], name_len);
            break;
        }
        i += ad_length;
    }

    // Check against known peripherals
    for (int i = 0; known_apple_devices[i].name_prefix != NULL; i++) {
        if (strstr(device_name, known_apple_devices[i].name_prefix) != NULL) {
            return true;
        }
    }

    return false;
}
```

### Complete Apple Filter with Peripheral Support

```c
bool should_process_apple_advertisement(const struct ble_gap_disc_desc *disc) {
    // Check if it has Apple manufacturer data
    if (!is_apple_device(disc->data, disc->length_data)) {
        return true; // Not Apple, process it
    }

    // It's an Apple device - check if it's a peripheral we care about
    if (is_real_apple_peripheral(disc->data, disc->length_data)) {
        return true; // Real peripheral, process it
    }

    // Check if it's a beacon
    if (is_apple_beacon(disc->data, disc->length_data)) {
        return false; // Beacon, skip it
    }

    // Unknown Apple device - be conservative and skip it
    return false;
}
```

---

## Code Snippets

### Complete ESP-IDF NimBLE Implementation

```c
#include "host/ble_hs.h"
#include "host/ble_gap.h"

#define APPLE_COMPANY_ID 0x004C

// Check if address is random
static bool is_random_address(const ble_addr_t *addr) {
    return (addr->val[5] & 0xC0) == 0xC0;
}

// Check if advertisement contains Apple manufacturer data
static bool has_apple_manufacturer_data(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        if (adv_data[i + 1] == 0xFF && ad_length >= 3) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];
            if (company_id == APPLE_COMPANY_ID) {
                return true;
            }
        }
        i += ad_length;
    }
    return false;
}

// Check if advertisement is an Apple beacon (Continuity/FindMy/iBeacon)
static bool is_apple_beacon(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        if (adv_data[i + 1] == 0xFF && ad_length >= 4) {
            uint16_t company_id = (adv_data[i + 3] << 8) | adv_data[i + 2];

            if (company_id == APPLE_COMPANY_ID) {
                uint8_t type = adv_data[i + 4];

                // Known Apple beacon types
                switch (type) {
                    case 0x02:  // iBeacon
                    case 0x05:  // Handoff
                    case 0x07:  // Tethering
                    case 0x08:  // Nearby Action
                    case 0x09:  // Nearby Info
                    case 0x0A:  // FindMy
                    case 0x0C:  // Handoff v2
                    case 0x0D:  // AirDrop
                    case 0x10:  // Proximity Pairing
                    case 0x12:  // FindMy (newer)
                        return true;
                    default:
                        break;
                }
            }
        }
        i += ad_length;
    }
    return false;
}

// Check if advertisement contains a device name
static bool has_device_name(const uint8_t *adv_data, uint8_t length) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        uint8_t ad_type = adv_data[i + 1];
        if (ad_type == 0x08 || ad_type == 0x09) {  // Shortened or Complete Local Name
            return true;
        }
        i += ad_length;
    }
    return false;
}

// Extract device name from advertisement
static bool get_device_name(const uint8_t *adv_data, uint8_t length, char *name, size_t max_len) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t ad_length = adv_data[i];
        if (ad_length == 0) break;

        uint8_t ad_type = adv_data[i + 1];
        if (ad_type == 0x08 || ad_type == 0x09) {
            uint8_t name_len = ad_length - 1;
            if (name_len >= max_len) name_len = max_len - 1;
            memcpy(name, &adv_data[i + 2], name_len);
            name[name_len] = '\0';
            return true;
        }
        i += ad_length;
    }
    return false;
}

// Check if it's a known Apple peripheral (not a beacon)
static bool is_apple_peripheral(const uint8_t *adv_data, uint8_t length) {
    char name[32];

    if (!get_device_name(adv_data, length, name, sizeof(name))) {
        return false;
    }

    // Known Apple peripherals
    const char *peripherals[] = {
        "Magic Mouse",
        "Magic Keyboard",
        "Magic Trackpad",
        "AirPods",
        "Beats",
        NULL
    };

    for (int i = 0; peripherals[i] != NULL; i++) {
        if (strstr(name, peripherals[i]) != NULL) {
            return true;
        }
    }

    return false;
}

// Main filtering function
static bool should_process_device(const struct ble_gap_disc_desc *disc) {
    // Strategy 1: Only process connectable advertisements
    if (disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
        disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
        return false;
    }

    // Strategy 2: Check for Apple beacons
    if (is_apple_beacon(disc->data, disc->length_data)) {
        return false;  // Skip beacons
    }

    // Strategy 3: If it's Apple but not a beacon, check if it's a peripheral
    if (has_apple_manufacturer_data(disc->data, disc->length_data)) {
        return is_apple_peripheral(disc->data, disc->length_data);
    }

    // Strategy 4: Prefer devices with names
    if (!has_device_name(disc->data, disc->length_data)) {
        // No name and random address = likely noise
        if (is_random_address(&disc->addr)) {
            return false;
        }
    }

    return true;
}

// GAP event handler with filtering
static int gap_event_handler(struct ble_gap_event *event, void *arg) {
    switch (event->type) {
        case BLE_GAP_EVENT_DISC: {
            // Apply filtering
            if (!should_process_device(&event->disc)) {
                return 0;  // Skip this device
            }

            // Log the device
            char name[32] = "Unknown";
            get_device_name(event->disc.data, event->disc.length_data, name, sizeof(name));

            ESP_LOGI("BLE", "Device found: %s, RSSI: %d, Addr: %s",
                     name,
                     event->disc.rssi,
                     addr_str(event->disc.addr.val));

            // Process the device (connect, etc.)
            // ...

            break;
        }

        // Handle other events...
        default:
            break;
    }

    return 0;
}
```

### Parsing Example with NimBLE

```c
#include "host/ble_hs_adv.h"

static void parse_advertisement(const struct ble_gap_disc_desc *disc) {
    struct ble_hs_adv_fields fields;
    int rc;

    // Parse advertisement fields using NimBLE helper
    rc = ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data);
    if (rc != 0) {
        return;
    }

    // Check manufacturer data
    if (fields.mfg_data != NULL && fields.mfg_data_len >= 2) {
        uint16_t company_id = (fields.mfg_data[1] << 8) | fields.mfg_data[0];

        if (company_id == APPLE_COMPANY_ID) {
            ESP_LOGI("BLE", "Apple device detected");

            if (fields.mfg_data_len >= 3) {
                uint8_t type = fields.mfg_data[2];
                ESP_LOGI("BLE", "Continuity type: 0x%02X", type);

                if (type == 0x12 && fields.mfg_data_len >= 25) {
                    ESP_LOGI("BLE", "FindMy beacon detected");
                } else if (type == 0x02 && fields.mfg_data_len >= 23) {
                    ESP_LOGI("BLE", "iBeacon detected");
                }
            }
        }
    }

    // Check for device name
    if (fields.name != NULL && fields.name_len > 0) {
        ESP_LOGI("BLE", "Name: %.*s", fields.name_len, fields.name);
    }
}
```

### Logging/Debugging Helper

```c
static void log_advertisement_details(const struct ble_gap_disc_desc *disc) {
    char addr_str_buf[18];
    sprintf(addr_str_buf, "%02x:%02x:%02x:%02x:%02x:%02x",
            disc->addr.val[5], disc->addr.val[4], disc->addr.val[3],
            disc->addr.val[2], disc->addr.val[1], disc->addr.val[0]);

    ESP_LOGI("BLE", "========================================");
    ESP_LOGI("BLE", "Address: %s (%s)", addr_str_buf,
             disc->addr.type == BLE_ADDR_PUBLIC ? "PUBLIC" : "RANDOM");
    ESP_LOGI("BLE", "RSSI: %d dBm", disc->rssi);
    ESP_LOGI("BLE", "Event Type: 0x%02X", disc->event_type);

    switch (disc->event_type) {
        case BLE_HCI_ADV_RPT_EVTYPE_ADV_IND:
            ESP_LOGI("BLE", "  Type: ADV_IND (Connectable undirected)");
            break;
        case BLE_HCI_ADV_RPT_EVTYPE_DIR_IND:
            ESP_LOGI("BLE", "  Type: DIR_IND (Connectable directed)");
            break;
        case BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND:
            ESP_LOGI("BLE", "  Type: NONCONN_IND (Non-connectable)");
            break;
        case BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND:
            ESP_LOGI("BLE", "  Type: SCAN_IND (Scannable)");
            break;
    }

    // Check for Apple data
    if (has_apple_manufacturer_data(disc->data, disc->length_data)) {
        ESP_LOGI("BLE", "Apple Device: YES");

        if (is_apple_beacon(disc->data, disc->length_data)) {
            ESP_LOGI("BLE", "Apple Beacon: YES");
        }

        if (is_apple_peripheral(disc->data, disc->length_data)) {
            ESP_LOGI("BLE", "Apple Peripheral: YES");
        }
    }

    // Dump raw data
    ESP_LOGI("BLE", "Advertisement Data (%d bytes):", disc->length_data);
    for (uint8_t i = 0; i < disc->length_data; i++) {
        printf("%02x ", disc->data[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");

    ESP_LOGI("BLE", "========================================");
}
```

---

## Performance Considerations

### Filtering Impact

| Strategy | Devices Filtered | CPU Impact | Memory Impact |
|----------|------------------|------------|---------------|
| Advertisement Type Only | ~60-70% | Very Low | None |
| Apple Company ID Blacklist | ~80-90% | Low | None |
| Smart Filter (Recommended) | ~85-95% | Medium | Low |
| RSSI + Smart Filter | ~90-98% | Medium | Low |
| Whitelist with Tracking | ~95-99% | High | Medium |

### Optimization Tips

1. **Early Return**: Check advertisement type first (fastest filter)
2. **Short-circuit Evaluation**: Use `&&` and `||` effectively
3. **Cache Decisions**: Track known beacons to avoid re-parsing
4. **Batch Processing**: Process advertisements in batches if possible

```c
// Optimized filtering with early returns
static bool should_process_device_optimized(const struct ble_gap_disc_desc *disc) {
    // Fastest check first: advertisement type
    if (disc->event_type == BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND) {
        return false;  // Non-connectable = beacon
    }

    // Quick length check before parsing
    if (disc->length_data < 4) {
        return true;  // Too short for Apple beacon
    }

    // Parse for Apple data (more expensive)
    if (is_apple_beacon(disc->data, disc->length_data)) {
        return false;
    }

    return true;
}
```

---

## Summary

To effectively filter Apple beacons while preserving real device visibility:

1. **Filter non-connectable advertisements** - removes 60-70% of beacons
2. **Detect Apple Company ID (0x004C)** - identifies all Apple devices
3. **Check Continuity type codes** - distinguishes beacons from peripherals
4. **Look for device names** - real devices usually advertise names
5. **Consider MAC address type** - public addresses are more likely real devices
6. **Whitelist known Apple peripherals** - Magic Mouse, AirPods, etc.

The recommended approach is the **Smart Filter** strategy, which combines multiple techniques for optimal results.

---

## References

- ESP-IDF BLE Examples: `ESP-IDF examples/bluetooth/nimble/`
- Bluetooth Core Specification v5.4
- Apple Continuity Protocol (reverse-engineered)
- iBeacon Specification
- FindMy Network Protocol (reverse-engineered)

## Changelog

- **2025-12-23**: Initial guide created
