# BLE Fingerprinting Findings

Field data collected from 25k+ BLE advertisements. Key learnings for device identification.

## Apple Devices

**Continuity Protocol (Mfr ID 0x004C)**

Apple devices broadcast Continuity messages with a consistent structure:
- Byte 0: Type (0x10=Nearby Info, 0x07=AirPods, 0x12=FindMy, etc.)
- Bytes 1-4: Varies by type
- Bytes 5-7: **Auth tag** - stable identifier across MAC rotations

The auth tag provides reliable identity even as MACs rotate every ~15 minutes. Extract with:
```c
uint32_t auth_tag = (mfr_data[5] << 16) | (mfr_data[6] << 8) | mfr_data[7];
```

**Continuity Types Observed:**
| Type | Name | Notes |
|------|------|-------|
| 0x10 | Nearby Info | Most common, general presence |
| 0x07 | AirPods | Headphone status |
| 0x12 | FindMy | Location beacons |
| 0x0C | Handoff | Cross-device continuity |
| 0x05 | AirDrop | File sharing nearby |

## Samsung Devices

**Multi-Pattern Problem (Mfr ID 0x0075)**

Samsung devices broadcast multiple different advertisement patterns from the same physical device, causing duplicate fingerprints. The manufacturer data varies significantly between broadcasts.

**Recommendation:** For Samsung, use MAC-only fingerprinting. Their MACs are more stable than Apple's, and mfr_data creates false duplicates.

## Service UUIDs

Devices without manufacturer data often advertise service UUIDs instead. These provide device category identification:

| UUID | Service | Example Device |
|------|---------|----------------|
| 0x180A | Device Information | Ember Mug |
| 0x180D | Heart Rate | Fitness trackers |
| 0x1820 | Internet Protocol | FELLOW kettle |
| 0x3456 | Custom | NVIDIA SHIELD |
| 0xFD6F | COVID Exposure | Contact tracing |
| 0xFFEE | Custom | PLWF106 |

## GAP Appearance

The appearance field indicates device category:

| Value | Category |
|-------|----------|
| 0x0000 | Unknown |
| 0x03C1 | Keyboard |
| 0x03C2 | Mouse |
| 0x0340 | Heart Rate Sensor |
| 0x00C0 | Watch |

Most devices don't set appearance (0x0000). When present, it's useful for categorization.

## Unknown Devices (Mfr ID 0x0000)

Devices with no manufacturer ID typically:
- Have empty manufacturer data
- Rely on service UUIDs for identification
- Include smart home devices, fitness equipment, custom hardware

**Identification strategy:** Check service UUIDs first, then device name, then appearance.

## Fingerprinting Priority

1. **Apple (0x004C):** Use auth tag (bytes 5-7) + continuity type
2. **Samsung (0x0075):** Use MAC address only
3. **Named devices:** Use device name + mfr_id
4. **Service UUID devices:** Use UUID combination
5. **Fallback:** MAC + any available mfr_data

## Environment Stats (Sample Data)

From 25k advertisements collected in apartment setting:
- 202 unique device fingerprints
- 165 unique MAC addresses
- 153 unique Apple auth tags
- ~37 MAC rotations detected (Apple privacy feature)

Common neighbor devices: smart kettles, robot vacuums, smart mugs, fitness equipment, streaming devices.
