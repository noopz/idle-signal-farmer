# Analysis of mfr_id=0x0000 (Unknown Manufacturer) Devices

## Summary

**Total entries:** 801 (42.8% of all BLE advertisements)
**Unique devices:** 9 distinct devices

**Key Finding:** ALL devices with mfr_id=0x0000 have **completely empty** manufacturer hex data. This means these devices either:
1. Do NOT include a manufacturer data field (AD type 0xFF) in their BLE advertisements
2. Include an invalid/malformed manufacturer data field

This is unusual but legitimate - not all BLE devices include manufacturer-specific data in their advertisements.

---

## 1. ALL UNIQUE DEVICES (by hash)

### Device 1: EKG-93-b3-44 (Neighbor's Device)
- **Hash:** 7E1D51AE034440E5
- **MAC Address:** 46:B3:93:55:B5:94
- **Address Type:** 0 (Public)
- **MFR Hex:** (completely empty)
- **Occurrences:** 442 (55.2% of unknown devices)
- **Identification:** ECG/EKG monitor or health device based on naming pattern

### Device 2: FELLOW518F (Neighbor's Device)
- **Hash:** 963AA305FA26C8D0
- **MAC Address:** 8F:51:19:97:1C:00
- **Address Type:** 0 (Public)
- **MFR Hex:** (completely empty)
- **Occurrences:** 314 (39.2% of unknown devices)
- **Identification:** Likely Fellow brand smart mug/kettle (similar to Ember Ceramic Mug)

### Device 3: Unknown Random Device
- **Hash:** 93E9785913210BB9
- **MAC Address:** 5A:13:81:D5:5A:34
- **Address Type:** 1 (Random)
- **MFR Hex:** (completely empty)
- **Occurrences:** 29 (3.6% of unknown devices)
- **Identification:** Likely Apple device (see Section 5)

### Device 4: Unknown Device
- **Hash:** BDE79AE6B2676365
- **MAC Address:** 18:8F:BD:A9:24:32
- **Address Type:** 0 (Public)
- **MFR Hex:** (completely empty)
- **Occurrences:** 9

### Device 5: Unknown Device
- **Hash:** D302EC4A3E0A5B8E
- **MAC Address:** 5A:CE:C6:EA:B9:4C
- **Address Type:** 0 (Public)
- **MFR Hex:** (completely empty)
- **Occurrences:** 2

### Device 6: OKIN-774562
- **Hash:** F755AC11F4DDB601
- **MAC Address:** 83:05:D7:33:E9:D7
- **Address Type:** 1 (Random)
- **MFR Hex:** (completely empty)
- **Occurrences:** 2
- **Identification:** OKIN/Logicdata actuator/motor controller (adjustable beds/desks)

### Device 7: Unknown Random Device
- **Hash:** AD2D7A9D2B1A904C
- **MAC Address:** A6:CE:14:F3:4C:0A
- **Address Type:** 1 (Random)
- **MFR Hex:** (completely empty)
- **Occurrences:** 1

### Device 8: WBB5BP0167257
- **Hash:** E514E26D01B7798E
- **MAC Address:** 95:48:3C:ED:46:CD
- **Address Type:** 1 (Random)
- **MFR Hex:** (completely empty)
- **Occurrences:** 1
- **Identification:** Unknown, possibly industrial/commercial equipment

### Device 9: OKIN-774562 (alternate hash)
- **Hash:** 0A3ED9570F238B91
- **MAC Address:** 83:05:D7:33:E9:D7
- **Address Type:** 1 (Random)
- **MFR Hex:** (completely empty)
- **Occurrences:** 1
- **Note:** Same MAC as Device 6 but different hash (likely different advertisement content)

---

## 2. MFR_HEX FIELD ANALYSIS

**Critical Finding:** 100% of devices with mfr_id=0x0000 have **EMPTY** mfr_hex fields.

- **Devices with empty mfr_hex:** 9 (100%)
- **Devices with mfr_hex data:** 0 (0%)

### What This Means

These devices are NOT broadcasting manufacturer-specific data (BLE AD type 0xFF) in their advertisements. The code sets mfr_id=0x0000 when:
1. No manufacturer data field is present in the advertisement
2. The manufacturer data field is present but malformed

This is **legitimate behavior** - the BLE specification does NOT require devices to include manufacturer data. These devices are advertising using only:
- Device name (if present)
- Service UUIDs (if present)
- Other standard BLE advertisement fields

---

## 3. DEVICES GROUPED BY NAME PATTERNS

### Named Devices (4 distinct names)

#### EKG-93-b3-44
- **Pattern:** Medical/health device naming
- **Unique devices:** 1
- **Total occurrences:** 442
- **Analysis:** ECG/EKG monitor, likely consumer health device
- **Note:** Confirmed neighbor device

#### FELLOW518F
- **Pattern:** Brand name + model/serial
- **Unique devices:** 1
- **Total occurrences:** 314
- **Analysis:** Fellow brand product (known for temperature-controlled mugs/kettles)
- **Comparison:** Similar to "Ember Ceramic Mug" (which HAS manufacturer ID 0x03C1)
- **Note:** Confirmed neighbor device

#### OKIN-774562
- **Pattern:** Brand name + serial number
- **Unique devices:** 2 (different advertisement hashes)
- **Total occurrences:** 3
- **Analysis:** OKIN/Logicdata linear actuator controller for adjustable furniture
- **Note:** Same MAC address but different hashes suggests varying advertisement content

#### WBB5BP0167257
- **Pattern:** Serial number or model code
- **Unique devices:** 1
- **Total occurrences:** 1
- **Analysis:** Unknown, possibly industrial/commercial equipment

### Unnamed Devices (5 devices with no name)

All remaining devices broadcast without device names in their advertisements.

---

## 4. ADDRESS TYPE ANALYSIS & PATTERNS

### Public Addresses (Type 0): 767 entries (95.8%)
- **46:B3:93:55:B5:94** - EKG-93-b3-44 (442 occurrences)
- **8F:51:19:97:1C:00** - FELLOW518F (314 occurrences)
- **18:8F:BD:A9:24:32** - Unnamed (9 occurrences)
- **5A:CE:C6:EA:B9:4C** - Unnamed (2 occurrences)

### Random Addresses (Type 1): 34 entries (4.2%)
- **5A:13:81:D5:5A:34** - Unnamed, likely Apple (29 occurrences)
- **83:05:D7:33:E9:D7** - OKIN-774562 (3 occurrences)
- **A6:CE:14:F3:4C:0A** - Unnamed (1 occurrence)
- **95:48:3C:ED:46:CD** - WBB5BP0167257 (1 occurrence)

### Key Pattern

**Public addresses dominate** (95.8%), which is unusual for modern consumer devices. Most smartphones, tablets, and wearables use random addresses for privacy. This suggests:
1. These are primarily **IoT/smart home devices** (mugs, health monitors, actuators)
2. These devices prioritize **persistent connectivity** over privacy
3. Manufacturers chose simpler implementations without random MAC rotation

---

## 5. POTENTIAL APPLE DEVICES ANALYSIS

Based on random address type and locally-administered MAC addresses (indicating privacy-conscious behavior typical of Apple devices):

### High Confidence Apple Device

**Device:** 5A:13:81:D5:5A:34
- **Address Type:** Random (privacy-preserving)
- **Locally Administered:** Yes (second hex digit 'A' has bit 2 set)
- **Occurrences:** 29
- **Evidence:**
  - Random MAC address (Apple standard practice)
  - Locally administered (privacy feature)
  - No manufacturer data (Apple devices can operate without it when not broadcasting Continuity)
  - Frequent appearances (29 times - suggests actively used device)
- **Likely:** iPhone, iPad, Mac, or Apple Watch in low-power mode or with Continuity disabled

### Possible Apple-Compatible Devices

**OKIN-774562 (83:05:D7:33:E9:D7)**
- Random address, locally administered
- Could be HomeKit-compatible device
- 3 total occurrences

**Unknown (A6:CE:14:F3:4C:0A)**
- Random address, locally administered
- Single occurrence - might be transient device

**WBB5BP0167257 (95:48:3C:ED:46:CD)**
- Random address, NOT locally administered
- Less likely to be Apple
- Single occurrence

### Why No Apple Manufacturer ID?

Apple devices broadcast manufacturer ID 0x004C when:
1. Advertising Continuity Protocol messages (AirDrop, Handoff, etc.)
2. Broadcasting AirPods pairing info
3. Participating in FindMy network

Apple devices may NOT broadcast manufacturer data when:
1. Continuity is disabled
2. Device is in low-power mode
3. Privacy settings restrict advertisement data
4. Device is not actively offering services

---

## 6. TECHNICAL EXPLANATION

### Why mfr_id=0x0000?

From the code analysis (`fingerprint.c` lines 175-185):

```c
case AD_TYPE_MANUFACTURER_DATA:  // 0xFF
    if (data_len >= 2) {
        features->manufacturer_id = field_data[0] | (field_data[1] << 8);
        // ... copy manufacturer data
    }
    break;
```

**The code sets mfr_id to 0x0000 when:**
- No AD type 0xFF field is present in the advertisement
- The manufacturer data field exists but is shorter than 2 bytes
- The manufacturer ID bytes are literally 0x00 0x00

Since the `mfr_hex` field is also empty for ALL these devices, we can conclude that **none of these devices include a manufacturer data field (AD type 0xFF) in their BLE advertisements.**

### Is This Normal?

**Yes!** The Bluetooth Core Specification does NOT require manufacturer data in advertisements. Devices can advertise using only:
- Device name (AD types 0x08 or 0x09)
- Service UUIDs (AD types 0x02, 0x03, 0x06, 0x07)
- Appearance (AD type 0x19)
- TX power (AD type 0x0A)
- Other standard fields

Many simple IoT devices, especially cost-optimized products, omit manufacturer data to save advertisement packet space (limited to 31 bytes in legacy BLE, extended in BLE 5.0).

---

## 7. DEVICE IDENTIFICATION SUMMARY

### Confirmed Identifications

1. **EKG-93-b3-44** - ECG/EKG health monitor (neighbor's device)
2. **FELLOW518F** - Fellow brand temperature-controlled mug/kettle (neighbor's device)
3. **OKIN-774562** - OKIN/Logicdata linear actuator for adjustable furniture
4. **5A:13:81:D5:5A:34** - Likely Apple device (iPhone/iPad/Mac) with Continuity disabled

### Unknown/Unidentified

1. **18:8F:BD:A9:24:32** - Public address, no name, 9 occurrences
2. **5A:CE:C6:EA:B9:4C** - Public address, no name, 2 occurrences
3. **A6:CE:14:F3:4C:0A** - Random address, no name, 1 occurrence
4. **95:48:3C:ED:46:CD** (WBB5BP0167257) - Random address, serial number name, 1 occurrence

---

## 8. RECOMMENDATIONS

### For Further Investigation

1. **Check Service UUIDs:** These devices may be advertising service UUIDs that could help identify them. The current CSV doesn't include service UUID data, but the code captures it.

2. **Capture Full Advertisement Data:** Modify the logging to include:
   - Service UUIDs (16-bit and 128-bit)
   - Appearance values
   - TX power levels
   - Complete/shortened name fields separately

3. **MAC Address Lookup:** For public addresses, perform OUI (Organizationally Unique Identifier) lookups:
   - `46:B3:93` - Unknown
   - `8F:51:19` - Unknown
   - `18:8F:BD` - Unknown
   - `5A:CE:C6` - Unknown

4. **Apple Device Confirmation:** For device `5A:13:81:D5:5A:34`, monitor for:
   - Appearance of Apple manufacturer data (0x004C) over time
   - Correlation with known Apple device activity
   - MAC address rotation patterns (Apple rotates MACs every 15 minutes typically)

### For Data Collection

Consider filtering or flagging these devices differently since they:
- Cannot be identified by manufacturer
- Require name-based or service UUID-based identification
- May be privacy-focused devices (Apple) or simple IoT devices (mugs, monitors)

---

## Conclusion

The 801 entries with `mfr_id=0x0000` represent 9 unique devices that do **NOT broadcast manufacturer-specific data** in their BLE advertisements. This is legitimate behavior, not an error.

**Key Takeaways:**
- 2 devices are confirmed neighbors (EKG monitor, Fellow mug) - 94.4% of unknown manufacturer traffic
- 1 device is likely an Apple product with Continuity disabled
- 1 device is an OKIN actuator controller
- 5 devices remain unidentified and need service UUID analysis
- ALL these devices have empty manufacturer data fields - this is by design, not a bug
