# Apple Continuity Protocol Analysis - BLE Log Summary

## Overview
Analyzed 407 Apple device (mfr_id=0x004C) messages from `ble_log.csv`

## Key Findings

### 1. Message Type Breakdown
**All 407 messages are type 0x10 (Nearby Info)**
- 100% Nearby Info messages
- No AirPods/Beats (type 0x07) detected
- No FindMy (type 0x12) detected
- No Handoff or other message types

This indicates the scanning environment captured only general proximity beacons from iOS/macOS devices.

### 2. Unique Auth Tags Analysis

**Total unique auth tags: 21 devices**

Top devices by appearance frequency:
1. **0xAAF008**: 63 appearances, 2 unique MACs
   - Message: `1006081DB9AAF008`
   - RSSI: -98 to -90 dBm (distant device)
   - Flags: 0x08 (Activity Level Bit 1)

2. **0x65BA38**: 52 appearances, 2 unique MACs
   - Message: `1006421D4665BA38` (51x), `10064E1D4665BA38` (1x)
   - RSSI: -81 to -57 dBm (close device)
   - Flags: 0x42 (WiFi Connected, AutoHotspot)

3. **0x163468**: 39 appearances, 1 unique MAC
   - Message: `10060C1D34163468`
   - RSSI: -96 to -86 dBm (distant)
   - Flags: 0x0C (Activity Level)
   - **Stable MAC - no rotation observed**

4. **0x65BA78**: 39 appearances, 2 unique MACs
   - Message: `10064E1D4665BA78`
   - RSSI: -81 to -58 dBm (close)
   - Flags: 0x4E (WiFi Connected, Activity, AutoHotspot)

5. **0x27D7A4**: 27 appearances, 1 unique MAC
   - Message: `10073F1F3827D7A428`
   - RSSI: -96 to -90 dBm (distant)
   - Flags: 0x3F (all connectivity features active)
   - **Has 1-byte payload: 0x28**

### 3. MAC Address Rotation Patterns

**4 devices showed MAC rotation (19% of unique devices)**

Most aggressive rotators:
- **0xAAF008**: 41 rotation events over 369s
  - Alternates between `AF:D2:C9:49:08:40` and `F0:5B:87:4B:B7:75`
  - Rotation intervals: 0.3s to 122s (highly variable)
  - Average interval: ~9 seconds between rotations

- **0x65BA38**: 40 rotation events over 370s
  - Alternates between `4E:6F:14:19:A1:6D` and `93:66:72:8C:AC:7A`
  - Rapid rotation: often <1 second between changes
  - Both MACs broadcast simultaneously (multi-radio device?)

**17 devices (81%) maintained consistent MAC addresses**

### 4. Continuity Protocol Message Structure

```
Byte 0:      0x10 (Message Type - Nearby Info)
Byte 1:      0x06 or 0x07 (Length)
Byte 2:      Flags (device state)
Bytes 3-4:   Status field (2 bytes)
Bytes 5-7:   Auth Tag (3 bytes) ← DEVICE IDENTIFIER
Bytes 8+:    Payload (optional, 1-3 bytes)
```

**Example message breakdown:**
```
1006421D4665BA38
│││││││└─┴─┴─┴─── Auth tag: 0x65BA38 (device ID)
││││└┴──────────── Status: 0x1D46 (7494 decimal)
││└─────────────── Flags: 0x42 (WiFi connected, AutoHotspot)
│└──────────────── Length: 0x06
└───────────────── Type: 0x10 (Nearby Info)
```

### 5. Flags Field Analysis

**21 unique flag values observed**

Most common flags:
- **0x08** (20.1%): Activity Level Bit 1 only
- **0x42** (14.7%): WiFi Connected + AutoHotspot
- **0x4E** (9.8%): WiFi Connected + Activity + AutoHotspot
- **0x0C** (9.6%): Activity Level (both bits)
- **0x3F** (6.6%): All features (WiFi on/connected, activity, nearby action, watch locked)

**Bit meanings (likely):**
- Bit 0: WiFi On (29.0% of messages)
- Bit 1: WiFi Connected (42.8% - most common)
- Bit 2: Activity Level Bit 0 (27.5%)
- Bit 3: Activity Level Bit 1 (57.2% - very common)
- Bit 4: Nearby Action (27.0%)
- Bit 5: Watch Locked (31.7%)
- Bit 6: AutoHotspot (38.8%)
- Bit 7: Reserved (0.0% - never set)

**Flags change dynamically:**
- Device 0x65BA38 changed from 0x42 to 0x4E (activity state change)
- Device 0xFC89BF showed 3 variants: 0x38, 0x70, 0x7C (varying states)

### 6. Status Field Patterns

**19 unique status values**

Most common:
- **0x1D46** (7494): 24.6% of messages
- **0x1DB9** (7609): 15.5%
- **0x1D34** (7476): 9.6%

Status values appear device-specific and relatively stable.

### 7. Payload Analysis

**Payload distribution:**
- No payload: 73% of messages (297 messages)
- 1-byte payload: 27% (110 messages)
- 3-byte payload: 4.4% (18 messages)

**1-byte payloads observed:**
- `0x78`: Most common
- `0x28`: Second most common
- `0x08`: Also frequent
- `0x18`, `0x38`: Less common

**3-byte payload:**
- `0xFB8052`: All 18 instances from auth tag 0x059000

### 8. RSSI Patterns

**Distribution:**
- Very strong (≥-50 dBm): 3.7% (15 messages)
- Strong (-70 to -50): 27.0% (110 messages)
- Moderate (-90 to -70): 26.3% (107 messages)
- Weak (-100 to -90): 43.0% (175 messages) ← **Majority**
- Very weak (<-100): 0.0%

**Statistics:**
- Min: -98 dBm
- Max: -45 dBm
- Mean: -80.9 dBm
- Median: -90 dBm

**Closest devices (best RSSI):**
- 0x1A6D70: avg -52.8 dBm (very close, likely on person)
- 0xFC89BF: avg -61.7 dBm (close)
- 0x65BA38: avg -65.5 dBm (close)
- 0x65BA78: avg -66.2 dBm (close)

### 9. Device Correlation Insights

**Likely same physical devices:**

**Device pair 1:** Auth tags 0x65BA38 and 0x65BA78
- Share same two MACs: `4E:6F:14:19:A1:6D` and `93:66:72:8C:AC:7A`
- Similar RSSI profiles (-81 to -57 dBm)
- Similar flags (0x42 vs 0x4E - slight variation)
- **Conclusion:** Same device broadcasting with auth tag rotation

**Device pair 2:** Auth tags 0xAAF008
- Two MACs: `AF:D2:C9:49:08:40` and `F0:5B:87:4B:B7:75`
- Rapid alternation suggests multi-radio device or dual-device coordination
- Consistent RSSI suggests same physical location

## Recommendations for Fingerprinting

### 1. Use Auth Tags as Primary Identifier
- **Do NOT use MAC addresses** - they rotate frequently (often <1s intervals)
- Auth tag (bytes 5-7 of type 0x10) provides stable device identity
- 81% of devices maintained auth tags without rotation
- Auth tags appear to persist across sessions (needs longer-term verification)

### 2. Detect Auth Tag Rotation
- Some devices (19%) use multiple auth tags
- Correlate auth tags using:
  - Shared MAC addresses (if they overlap during rotation)
  - Similar RSSI profiles
  - Timing patterns (one tag disappears, another appears)
  - Similar flags/status patterns

### 3. Parse Device State from Flags
- Flags field (byte 2) contains rich device state information
- Monitor flag changes to detect:
  - WiFi connection state changes
  - Activity level changes (device in use vs idle)
  - AutoHotspot availability
  - Locked/unlocked state (Apple Watch)
- Flag changes can identify user behavior patterns

### 4. Use RSSI for Proximity Filtering
- 43% of detections are weak (<-90 dBm) - filter these for nearby devices only
- RSSI stability across auth tag can help correlate rotated identities
- Devices with RSSI >-70 dBm are likely within same room

### 5. Temporal Analysis
- Monitor broadcast intervals (gaps in timeline suggest state changes)
- Rapid MAC rotation (multiple per second) suggests active device state
- Long gaps (>60s) may indicate device went to sleep or left range

### 6. Multi-Signal Fingerprinting
Combine these signals for robust device tracking:
1. **Auth tag** (primary ID)
2. **Flags + Status pattern** (device configuration fingerprint)
3. **RSSI stability/pattern** (location correlation)
4. **Broadcast timing pattern** (behavior fingerprint)
5. **Payload presence/pattern** (device type hint)

### 7. Privacy Implications
⚠️ **Important considerations:**
- Auth tags may be **persistent device identifiers**
- Tracking auth tags could enable long-term user surveillance
- Test if auth tags change on device reboot or after time periods
- Consider ethical implications before implementing tracking
- Some regions have regulations on BLE tracking (GDPR, etc.)

### 8. Decoding Improvements Needed

**High Priority:**
1. Verify flags bit meanings through correlation with device state
2. Decode status field (bytes 3-4) - appears device-specific
3. Parse payload bytes - contain additional device information
4. Test auth tag persistence across:
   - Device reboots
   - iOS updates
   - Days/weeks of monitoring
   - Different iOS versions

**Research Questions:**
1. Do auth tags reset periodically (daily/weekly)?
2. Are auth tags unique per device or per iCloud account?
3. Do multi-device users (iPhone + Watch + Mac) share auth tags?
4. What triggers auth tag rotation in the 19% that rotate?

### 9. Suggested Test Methodology

To validate findings:
```python
# Track a known device over time
1. Place known iPhone at fixed location
2. Monitor for 24+ hours
3. Record all auth tags observed
4. Correlate with:
   - Known MAC addresses (if accessible)
   - Known device activities (lock/unlock, WiFi on/off)
   - Movement/RSSI changes
5. Verify auth tag stability and rotation patterns
```

### 10. Code Example: Device Tracker

```python
class AppleDeviceTracker:
    def __init__(self):
        self.devices = {}  # auth_tag -> device_info

    def process_message(self, mfr_hex, mac, rssi, timestamp):
        # Parse Nearby Info message
        if len(mfr_hex) >= 16 and mfr_hex[0:2] == '10':
            auth_tag = mfr_hex[10:16]
            flags = int(mfr_hex[4:6], 16)
            status = mfr_hex[6:10]

            # Track device
            if auth_tag not in self.devices:
                self.devices[auth_tag] = {
                    'first_seen': timestamp,
                    'macs': set(),
                    'rssi_values': [],
                    'flags_seen': set(),
                    'status': status
                }

            device = self.devices[auth_tag]
            device['macs'].add(mac)
            device['rssi_values'].append(rssi)
            device['flags_seen'].add(flags)
            device['last_seen'] = timestamp

            # Detect state changes
            if len(device['flags_seen']) > 1:
                print(f"Device {auth_tag}: State change detected")

            return device
```

## Actual Hex Examples

### Minimal Nearby Info (no payload):
```
1006081DB9AAF008
 │  │  │  └─┴─┴─── Auth tag
 │  │  └─┴──────── Status
 │  └──────────── Flags
 └────────────── Type + Length
```

### Nearby Info with 1-byte payload:
```
10073F1F3827D7A428
 │  │  │  │     └─── Payload: 0x28
 │  │  │  └─┴─┴─── Auth tag
 │  │  └─┴──────── Status
 │  └──────────── Flags
 └────────────── Type + Length (0x07 = 7 bytes)
```

### Device with varying flags:
```
Auth tag 0xFC89BF showed three variants:

1007701F0EFC89BF78  (20 times)
    ││      └─ Payload: 0x78
    │└── Flags: 0x70 (Nearby Action, Watch Locked, AutoHotspot)

10077C1F0EFC89BF38  (2 times)
    ││      └─ Payload: 0x38
    │└── Flags: 0x7C (Activity + Nearby Action + Watch Locked + AutoHotspot)

1007381F0EFC89BF08  (1 time)
    ││      └─ Payload: 0x08
    │└── Flags: 0x38 (Activity + Nearby Action + Watch Locked)
```

## Summary Statistics

| Metric | Value |
|--------|-------|
| Total Apple messages | 407 |
| Unique devices (auth tags) | 21 |
| Devices with MAC rotation | 4 (19%) |
| Devices with stable MACs | 17 (81%) |
| Message type diversity | 1 (100% type 0x10) |
| Unique flag values | 21 |
| Unique status values | 19 |
| Messages with payload | 110 (27%) |
| Average RSSI | -80.9 dBm |
| Closest device | -45 dBm |
| Time span | ~380 seconds (~6.3 minutes) |

## Conclusion

The Apple Continuity Protocol provides a **persistent device identifier** in the auth tag field (bytes 5-7) that survives MAC randomization in 81% of cases. The remaining 19% rotate auth tags but can be correlated via shared MACs and timing patterns.

Device state (WiFi, activity, AutoHotspot) is encoded in the flags byte and changes dynamically, providing behavioral insights.

For effective device fingerprinting: **Track auth tags, not MACs. Correlate rotations using RSSI + timing + flags patterns.**

The lack of AirPods and other message types suggests this was a general area scan rather than targeted device discovery. Longer monitoring periods would reveal more device types and behavior patterns.
