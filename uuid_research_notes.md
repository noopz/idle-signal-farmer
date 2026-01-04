# BLE Service UUID Research Notes

## Analysis Date
2025-12-23

## Data Source
- File: `ble_log.csv`
- Total entries: 25,150
- Devices advertising services: 13

## Service UUID Summary

### Total Statistics
- **Unique service UUIDs found**: 7
- **Total service UUID advertisements**: 4,615
- **Standard vs Proprietary ratio**: 1.45:1 (proprietary:standard)

---

## 1. ALL UNIQUE SERVICE UUIDs (Sorted by Occurrence)

| UUID | Occurrences | Device Count | Description |
|------|-------------|--------------|-------------|
| 0xFFEE | 1,899 | 1 | Unknown Proprietary |
| 0x1820 | 1,849 | 1 | Internet Protocol Support (Standard) |
| 0x3456 | 824 | 7 | Unknown Proprietary |
| 0x180A | 31 | 1 | Device Information (Standard) |
| 0xFE78 | 7 | 1 | Unknown Vendor |
| 0xFCE0 | 3 | 1 | Unknown Vendor |
| 0xFE03 | 2 | 1 | Unknown Vendor |

---

## 2. KNOWN STANDARD SERVICE UUIDs

### 0x1820 - Internet Protocol Support
- **Occurrences**: 1,849
- **Device**: `8F:51:19:97:1C:00` (FELLOW518F)
- **Description**: Standard GATT service for IP-based connectivity over BLE
- **Use case**: Allows BLE devices to use IPv6 over BLE (6LoWPAN)

### 0x180A - Device Information
- **Occurrences**: 31
- **Device**: `F7:F6:62:88:4D:F0` (Ember Ceramic Mug)
- **Manufacturer**: 0x03C1
- **Description**: Standard GATT service containing device metadata
- **Typical info**: Manufacturer name, model number, serial number, firmware revision

---

## 3. DEVICES BY SERVICE UUID

### UUID: 0xFFEE (Unknown Proprietary)
**Device**: AF:70:00:BF:06:E0 - **PLWF106**
- Manufacturer ID: 0x06E0
- Occurrences: 1,899
- Notes: Most frequently advertising device in dataset
- Possible identification: Smart home/IoT device (PLWF prefix suggests "PL WiFi" or similar)

### UUID: 0x1820 (Internet Protocol Support)
**Device**: 8F:51:19:97:1C:00 - **FELLOW518F**
- Occurrences: 1,849
- Notes: Using standard IPv6-over-BLE service

### UUID: 0x3456 (Unknown Proprietary)
**7 Devices - All named "SHIELD"**:
- 0A:A9:E9:FB:0B:6F - SHIELD
- 3A:8F:97:0D:98:4F - SHIELD
- 61:79:71:5B:D9:4C - SHIELD
- 84:88:C5:02:76:7D - SHIELD
- A1:C3:0D:60:70:40 - SHIELD
- D2:26:0C:C6:11:46 - SHIELD
- EC:75:79:AA:A1:55 - SHIELD

**Characteristics**:
- All use Manufacturer ID: 0xFFFF (reserved/invalid - suggests randomization)
- Total occurrences: 824
- Pattern: Multiple devices with identical name broadcasting same proprietary UUID
- Hypothesis: Could be gaming controllers, Pokemon-related peripherals, or security devices

### UUID: 0x180A (Device Information)
**Device**: F7:F6:62:88:4D:F0 - **Ember Ceramic Mug**
- Manufacturer: 0x03C1
- Occurrences: 31
- Notes: Smart mug with temperature control

### UUID: 0xFE78 (Unknown Vendor)
**Device**: 18:8F:BD:A9:24:32 - (unnamed)
- Manufacturer: 0x0065 (Acer Inc.)
- Occurrences: 7
- Notes: FE78 is in reserved vendor range but not officially assigned

### UUID: 0xFCE0 (Unknown Vendor)
**Device**: C9:5A:A1:73:0B:C5 - **Aranet4 24C22**
- Manufacturer: 0x0702 (SAP SE)
- Occurrences: 3
- Notes: Aranet4 is a CO2/environmental sensor, FCE0 likely proprietary data service

### UUID: 0xFE03 (Unknown Vendor)
**Device**: E3:62:17:68:06:CA - (unnamed)
- Manufacturer: 0x003A (Hosiden Corporation)
- Occurrences: 2

---

## 4. INTERESTING FINDINGS & NEW SERVICES

### Notable Patterns

1. **SHIELD Device Cluster**
   - 7 identical devices all broadcasting UUID 0x3456
   - Invalid manufacturer ID (0xFFFF)
   - Could be related to the "Pokemon" nature of this capture
   - Possible Pokemon GO Plus or similar gaming peripheral

2. **High Proprietary Usage**
   - 2,735 proprietary service ads vs 1,880 standard service ads
   - Indicates many custom/vendor-specific implementations

3. **UUIDs NOT Seen** (from known standard list)
   - 0x1800 (Generic Access) - surprisingly absent
   - 0x1801 (Generic Attribute) - surprisingly absent
   - 0x180F (Battery Service) - common but not present
   - 0x180D (Heart Rate) - not present
   - 0x1812 (HID) - not present
   - 0xFE9F (Google Fast Pair) - not present
   - 0xFD6F (Exposure Notification) - not present
   - 0xFEAA (Eddystone) - not present
   - 0xFE2C (Tile) - not present

### Unknown/Proprietary UUIDs to Research

1. **0xFFEE** - Used by PLWF106 device
   - Could be custom WiFi bridge protocol
   - Needs reverse engineering

2. **0x3456** - Used by all SHIELD devices
   - Most interesting finding
   - Could be Pokemon-related if captured at Pokemon event
   - Needs protocol analysis

3. **0xFCE0** - Aranet4 CO2 sensor
   - Likely proprietary environmental data service
   - May contain CO2/temp/humidity readings

4. **0xFE78** - Acer device
   - In vendor reserved range (0xFE00-0xFEFF)
   - Not officially registered

5. **0xFE03** - Hosiden Corporation device
   - In vendor reserved range
   - Hosiden makes electronic components

---

## Comparison with Apartment Data

**Note**: No apartment data file found in project directory for comparison.
Unable to determine which services are "new" vs previously seen.

---

## Recommendations for Further Analysis

1. **Capture GATT characteristics** for UUID 0x3456 from SHIELD devices
2. **Monitor advertisement patterns** for the 7 SHIELD devices (timing, RSSI, location)
3. **Research "SHIELD" device name** - likely a product or codename
4. **Investigate PLWF106** - high advertisement frequency suggests important device
5. **Consider proximity analysis** - are SHIELD devices clustered in location/time?
