# BLE Service UUID Analysis Report
**Dataset**: `ble_log.csv`
**Date**: 2025-12-23
**Total Log Entries**: 25,150
**Capture Duration**: ~68 minutes (4,087 seconds)

---

## Executive Summary

This analysis examined 25,150 BLE advertisement records and identified **7 unique service UUIDs** across **13 devices** that advertise services. The data shows a significant presence of proprietary services (58.9% of advertisements) compared to standard GATT services (41.1%).

### Key Finding: "SHIELD" Device Cluster
The most significant discovery is a cluster of **7 devices all named "SHIELD"** advertising a proprietary service UUID **0x3456**. These devices appear progressively throughout the capture period and show coordinated behavior consistent with multiple instances of the same product type.

---

## 1. ALL UNIQUE SERVICE UUIDs (Sorted by Occurrence Count)

| Rank | UUID | Type | Description | Occurrences | Devices | % of Total |
|------|------|------|-------------|-------------|---------|------------|
| 1 | **0xFFEE** | Proprietary | Unknown Vendor | **1,899** | 1 | 41.1% |
| 2 | **0x1820** | Standard | Internet Protocol Support | **1,849** | 1 | 40.1% |
| 3 | **0x3456** | Proprietary | Unknown Vendor (SHIELD) | **824** | 7 | 17.9% |
| 4 | **0x180A** | Standard | Device Information | **31** | 1 | 0.7% |
| 5 | **0xFE78** | Proprietary | Unknown Vendor (Reserved) | **7** | 1 | 0.2% |
| 6 | **0xFCE0** | Proprietary | Unknown Vendor | **3** | 1 | 0.1% |
| 7 | **0xFE03** | Proprietary | Unknown Vendor (Reserved) | **2** | 1 | <0.1% |

**Total Service UUID Advertisements**: 4,615
**Standard Services**: 1,880 (40.7%)
**Proprietary Services**: 2,735 (59.3%)

---

## 2. DECODED STANDARD SERVICE UUIDs

### 0x1820 - Internet Protocol Support Service
- **Status**: ✅ FOUND
- **Occurrences**: 1,849
- **Device**: `8F:51:19:97:1C:00` (FELLOW518F)
- **Description**: Standard GATT service enabling IPv6 over BLE (6LoWPAN). Allows IP-based connectivity for IoT devices.
- **Usage**: This device is using BLE as an IP transport layer, likely for IoT/smart home applications.

### 0x180A - Device Information Service
- **Status**: ✅ FOUND
- **Occurrences**: 31
- **Device**: `F7:F6:62:88:4D:F0` (Ember Ceramic Mug)
- **Manufacturer**: 0x03C1
- **Description**: Standard service containing device metadata (manufacturer, model, serial number, firmware version).
- **Usage**: Smart temperature-controlled mug advertising its device information.

### Expected But NOT Found:
- ❌ **0x1800** - Generic Access (typically present on all GATT devices)
- ❌ **0x1801** - Generic Attribute (typically present on all GATT devices)
- ❌ **0x180F** - Battery Service (common in portable devices)
- ❌ **0x180D** - Heart Rate (fitness devices)
- ❌ **0x1812** - HID (keyboards, mice, game controllers)
- ❌ **0xFE9F** - Google Fast Pair (common in headphones/earbuds)
- ❌ **0xFD6F** - Exposure Notification (COVID tracking)
- ❌ **0xFEAA** - Eddystone (Google beacon protocol)
- ❌ **0xFE2C** - Tile (tracking devices)

---

## 3. DEVICES ADVERTISING EACH SERVICE UUID

### UUID 0xFFEE - Unknown Proprietary Service
**Most Advertised Service** (1,899 occurrences)

| Address | Name | Manufacturer | Ad Count | Avg RSSI |
|---------|------|--------------|----------|----------|
| AF:70:00:BF:06:E0 | PLWF106 | 0x06E0 | 1,899 | N/A |

**Analysis**:
- Single device with extremely high advertisement frequency
- "PLWF" prefix may indicate "PL WiFi" or similar smart home device
- Proprietary service suggests custom protocol for device-specific features
- Manufacturer ID 0x06E0 is non-standard

---

### UUID 0x1820 - Internet Protocol Support (Standard)
**Second Most Common** (1,849 occurrences)

| Address | Name | Manufacturer | Ad Count | Avg RSSI |
|---------|------|--------------|----------|----------|
| 8F:51:19:97:1C:00 | FELLOW518F | (none) | 1,849 | N/A |

**Analysis**:
- Fellow brand likely refers to Fellow Products (makers of coffee/tea equipment)
- Using standard IPv6-over-BLE for network connectivity
- No manufacturer ID in advertisements (unusual)

---

### UUID 0x3456 - Unknown Proprietary Service (SHIELD DEVICES)
**Third Most Common** (824 occurrences across 7 devices)

| Address | Name | Manufacturer | Ad Count | Avg RSSI | First Seen | RSSI Range |
|---------|------|--------------|----------|----------|------------|------------|
| 84:88:C5:02:76:7D | SHIELD | 0xFFFF | 217 | -83.3 dBm | 3,114,546 ms | -96 to -78 |
| EC:75:79:AA:A1:55 | SHIELD | 0xFFFF | 185 | -82.8 dBm | 2,418,956 ms | -95 to -79 |
| 61:79:71:5B:D9:4C | SHIELD | 0xFFFF | 121 | -82.1 dBm | 1,721,151 ms | -84 to -81 |
| 3A:8F:97:0D:98:4F | SHIELD | 0xFFFF | 100 | -88.0 dBm | 318,003 ms | -99 to -81 |
| A1:C3:0D:60:70:40 | SHIELD | 0xFFFF | 91 | -81.9 dBm | 1,017,259 ms | -83 to -80 |
| 0A:A9:E9:FB:0B:6F | SHIELD | 0xFFFF | 76 | -82.7 dBm | 3,827,283 ms | -99 to -79 |
| D2:26:0C:C6:11:46 | SHIELD | 0xFFFF | 34 | -92.7 dBm | 9,681 ms | -98 to -90 |

**Timeline Analysis**:
- **First appearance**: 9,681 ms (D2:26:0C:C6:11:46)
- **Last appearance**: 4,086,969 ms (0A:A9:E9:FB:0B:6F)
- **Capture span**: 68 minutes
- **Pattern**: Devices appear progressively over time

**Critical Observations**:
1. **Identical naming**: All 7 devices use the name "SHIELD"
2. **Invalid manufacturer ID**: All use 0xFFFF (reserved/broadcast value) - suggests intentional obfuscation or randomization
3. **Same service UUID**: All advertise proprietary service 0x3456
4. **Progressive appearance**: Devices appear at different times rather than all at once
5. **RSSI clustering**: Most devices at -81 to -84 dBm suggests similar distances from scanner

**Hypothesis**: These are likely:
- Multiple instances of the same product (e.g., gaming peripherals)
- Possibly Pokémon-related devices (given project name "ble-pokemon")
- Could be Pokémon GO Plus devices or similar gaming accessories
- The invalid manufacturer ID suggests deliberate MAC address randomization (privacy feature)

---

### UUID 0x180A - Device Information (Standard)

| Address | Name | Manufacturer | Ad Count |
|---------|------|--------------|----------|
| F7:F6:62:88:4D:F0 | Ember Ceramic Mug | 0x03C1 | 31 |

**Analysis**:
- Ember is a known brand for temperature-controlled drinkware
- Standard device information service for metadata
- Manufacturer 0x03C1 (Ember Technologies, Inc.)

---

### UUID 0xFE78 - Unknown Vendor Service

| Address | Name | Manufacturer | Ad Count |
|---------|------|--------------|----------|
| 18:8F:BD:A9:24:32 | (unnamed) | 0x0065 (Acer) | 7 |

**Analysis**:
- Acer device (manufacturer ID 0x0065)
- UUID 0xFE78 is in vendor-reserved range (0xFE00-0xFEFF) but not officially registered
- Possibly laptop/PC accessory or peripheral

---

### UUID 0xFCE0 - Unknown Vendor Service

| Address | Name | Manufacturer | Ad Count |
|---------|------|--------------|----------|
| C9:5A:A1:73:0B:C5 | Aranet4 24C22 | 0x0702 (SAP SE) | 3 |

**Analysis**:
- Aranet4 is a CO₂/environmental monitoring device
- UUID 0xFCE0 is proprietary service for sensor data
- Likely contains CO₂, temperature, humidity, and pressure readings

---

### UUID 0xFE03 - Unknown Vendor Service

| Address | Name | Manufacturer | Ad Count |
|---------|------|--------------|----------|
| E3:62:17:68:06:CA | (unnamed) | 0x003A (Hosiden) | 2 |

**Analysis**:
- Hosiden Corporation (manufacturer 0x003A) - Japanese electronics components manufacturer
- UUID 0xFE03 in vendor-reserved range
- Unknown device type

---

## 4. NEW/INTERESTING SERVICES vs Expected "Apartment Data"

**Note**: No apartment reference data file was found in the project directory for comparison.

### Unique/Interesting Findings in This Dataset:

1. **0x3456 (SHIELD devices)** - Most Interesting
   - Completely proprietary UUID not in any standard registry
   - 7 identical devices with same name and UUID
   - Invalid manufacturer ID (0xFFFF) suggests privacy/obfuscation
   - **This is the most significant finding** - warrants further investigation

2. **0xFFEE (PLWF106)** - High Activity
   - Proprietary service with highest advertisement count
   - Single device but very frequent broadcasts
   - Unknown protocol/purpose

3. **0x1820 (FELLOW518F)** - Expected
   - Standard IPv6-over-BLE service
   - Common in modern IoT devices
   - Fellow brand suggests coffee/kitchen appliance

4. **0xFCE0 (Aranet4)** - Expected
   - Environmental sensor with proprietary data service
   - Known product with documented features

5. **0xFE78 (Acer device)** - Unusual
   - Reserved vendor UUID without official registration
   - Unnamed device adds to mystery

### Services Notably Absent:
- No consumer tracking devices (Tile, AirTags)
- No fitness/health devices (heart rate, fitness trackers)
- No Google services (Fast Pair, Eddystone)
- No exposure notification (COVID tracking)
- No HID devices (keyboards, mice, game controllers)
- No headphones/audio devices
- No generic GATT services (0x1800, 0x1801)

---

## 5. RECOMMENDATIONS FOR FURTHER INVESTIGATION

### High Priority:
1. **SHIELD Devices (0x3456)**
   - Connect to one SHIELD device and enumerate GATT characteristics
   - Capture full advertisement packets including manufacturer data
   - Determine if these are Pokémon GO Plus or similar gaming devices
   - Investigate why manufacturer ID is 0xFFFF (invalid)
   - Check if devices have same hardware or are unique instances

2. **PLWF106 (0xFFEE)**
   - Identify product from "PLWF106" model name
   - Reverse engineer 0xFFEE service protocol
   - Understand why advertisement frequency is so high

### Medium Priority:
3. **Proximity/Location Analysis**
   - Use RSSI values to estimate device distances
   - Determine if SHIELD devices are clustered or distributed
   - Check for temporal patterns in SHIELD appearances

4. **Protocol Analysis**
   - Capture and decode 0x3456 GATT characteristics
   - Monitor for read/write operations
   - Look for identifiable data patterns

### Low Priority:
5. **Comparison Dataset**
   - Obtain "apartment data" for baseline comparison
   - Identify truly novel services vs. known environment

---

## CONCLUSION

This BLE capture reveals a diverse set of devices with a strong bias toward proprietary services (59.3% of advertisements). The most significant finding is the **cluster of 7 "SHIELD" devices** all advertising the proprietary service UUID **0x3456**, which warrants further investigation given the project name "ble-pokemon" and the unusual characteristics of these devices.

The absence of common consumer BLE devices (trackers, headphones, fitness devices) and the presence of specialized equipment (CO₂ sensor, smart mug, WiFi devices) suggests this capture was taken in a specific environment, possibly during a Pokémon-related event or location.

### Statistics Summary:
- **7 unique service UUIDs** (very low diversity)
- **13 devices** advertising services
- **59.3% proprietary** service usage
- **824 advertisements** from SHIELD devices alone
- **68-minute** capture window

The UUID 0x3456 used by SHIELD devices is the key mystery and represents a completely undocumented service worthy of protocol reverse engineering.
