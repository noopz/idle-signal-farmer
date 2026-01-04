# BLE Log Comprehensive Analysis Report
**File:** `ble_log.csv`
**Format:** NEW format with `appearance` and `svc_uuids` columns
**Generated:** 2025-12-23

---

## 1. BASIC STATISTICS

- **Total entries:** 2,744
- **Unique devices:** 34 (by hash)
- **Capture duration:** 472,798 ms (7.88 minutes)
- **First timestamp:** 5,786 ms
- **Last timestamp:** 478,584 ms
- **Average sightings per device:** 80.7

---

## 2. MANUFACTURER BREAKDOWN

| Manufacturer ID | Name | Entries | Percentage |
|----------------|------|---------|------------|
| `0x0000` | Unknown/Not Set | 1,263 | 46.0% |
| `0x004C` | Apple | 709 | 25.8% |
| `0x0075` | Samsung | 418 | 15.2% |
| `0x06E0` | Shenzhen Jingxun | 270 | 9.8% |
| `0xFFFF` | Reserved/Custom | 82 | 3.0% |
| `0x0065` | Unknown | 1 | 0.0% |
| `0x0702` | Unknown | 1 | 0.0% |

**Key Finding:** Nearly half (46%) of all entries have manufacturer ID `0x0000`, indicating devices not properly advertising manufacturer data.

---

## 3. SERVICE UUIDs FOUND

**Total unique service UUIDs:** 4
**Devices with service UUIDs:** 5 out of 34 (14.7% coverage)

### Service UUID Details

| UUID | Decoded Name | Occurrences | Devices |
|------|--------------|-------------|---------|
| `FFEE` | Custom/Proprietary | 270 | 1 |
| `1820` | Internet Protocol Support | 139 | 1 |
| `3456` | Unknown (non-standard) | 40 | 2 |
| `FE78` | Unknown (non-standard) | 1 | 1 |

### Devices with Service UUIDs

#### 1. PLWF106 (Shenzhen Jingxun)
- **Hash:** `FA16B003CE53E121`
- **Service:** `FFEE` (Custom/Proprietary)
- **Sightings:** 270
- **Analysis:** This is a custom IoT device using proprietary BLE services. "PLWF" likely indicates a WiFi-related device (possibly a smart plug or WiFi extender).

#### 2. FELLOW518F (Unknown Manufacturer)
- **Hash:** `963AA305FA26C8D0`
- **Service:** `1820` (Internet Protocol Support)
- **Sightings:** 139
- **Analysis:** Using IP support service suggests this is a BLE device with network connectivity, possibly acting as a bridge or gateway.

#### 3. SHIELD Devices (Reserved/Custom - 0xFFFF)
- **Hashes:** `BA25FAD2FC185B1A`, `65B5991A1F1AE23F`
- **Service:** `3456` (Unknown/Custom)
- **Sightings:** 10, 30
- **Analysis:** Two different "SHIELD" devices with the same custom service UUID. Manufacturer hex decodes to ASCII: `7e9ea2d3abda605d` - possibly identifier/serial data.

---

## 4. APPEARANCE VALUES

**Result:** NO appearance values found in any entries (0/34 devices = 0% coverage)

**Analysis:** The GAP Appearance characteristic is not being used by any devices in this capture. This is common as many devices don't implement this optional field. Service UUIDs are more reliable for device type identification.

---

## 5. UNKNOWN (0x0000) MANUFACTURER DEVICES - DEEP DIVE

**Total unknown devices:** 2

### Device 1: EKG-93-b3-44
- **Hash:** `7E1D51AE034440E5`
- **Sightings:** 1,039 (most seen device!)
- **Services:** None
- **Appearance:** None
- **MAC Address:** `46:B3:93:55:B5:94` (Public)
- **RSSI Range:** -75 to -82 dBm

**Identification:** The name "EKG" strongly suggests this is a **heart rate monitor or ECG device**. The lack of standard services (like `0x180D` Heart Rate Service) indicates it may use a proprietary protocol or be in a non-advertising state.

### Device 2: FELLOW518F
- **Hash:** `963AA305FA26C8D0`
- **Sightings:** 139
- **Services:** `1820` (Internet Protocol Support)
- **Appearance:** None
- **MAC Address:** `8F:51:19:97:1C:00` (Public)

**Identification:** As noted above, likely a network gateway or IoT bridge device.

---

## 6. TOP DEVICES BY SIGHTINGS

| Rank | Device Name | Manufacturer | Hash | Sightings | Services |
|------|-------------|--------------|------|-----------|----------|
| 1 | EKG-93-b3-44 | Unknown | `7E1D51AE034440E5` | 1,039 | None |
| 2 | Unnamed | Apple | `B6E0E751E483C871` | 328 | None |
| 3 | PLWF106 | Shenzhen Jingxun | `FA16B003CE53E121` | 270 | FFEE |
| 4 | Bespoke Jet Bot V | Samsung | `32DD4994E0F1710F` | 235 | None |
| 5 | 77" OLED | Samsung | `AD2D2657DEBD7A76` | 183 | None |
| 6 | FELLOW518F | Unknown | `963AA305FA26C8D0` | 139 | 1820 |
| 7 | Unnamed | Unknown | `D611265DD590DDB3` | 82 | None |
| 8 | Unnamed | Apple | `7AD8476A650BABAE` | 80 | None |
| 9 | Unnamed | Apple | `FE82F71ABF8EED72` | 66 | None |
| 10 | Unnamed | Apple | `A8D9BAE3125EB6F8` | 64 | None |

**Notable Devices:**
- **Bespoke Jet Bot V:** Samsung robot vacuum cleaner
- **77" OLED:** Samsung smart TV
- **Snooz-1B20:** White noise machine (rank 12, 42 sightings)

---

## 7. APPLE DEVICE ANALYSIS

**Total Apple devices:** 22
**Total Apple entries:** 709 (25.8% of all traffic)

### Apple BLE Payload Types Detected

Based on manufacturer hex data analysis:

| Type Code | Device Type | Example Hash | Sightings |
|-----------|-------------|--------------|-----------|
| `0x07` | **AirPods** | `7AD8476A650BABAE` | 80 |
| `0x06` | **Nearby/Continuity** | `B6E0E751E483C871` | 328 |
| `0x02` | **iBeacon** | `49273A75967D9AAF` | 24 |

**Analysis:** Most Apple devices are using "Nearby" broadcasts (type `0x06`) which are part of Apple's Continuity features (HandOff, Universal Clipboard, etc.). One device is broadcasting AirPods status, and another is an iBeacon.

**Privacy Note:** All Apple devices show as "Unnamed" with rotating MAC addresses (evident from the `1` in addr_type for random addresses), which is expected behavior for privacy.

---

## 8. SAMSUNG DEVICES

**Total Samsung entries:** 418 (15.2%)

Identified Samsung devices:
1. **Bespoke Jet Bot V** - Robot vacuum (235 sightings)
2. **77" OLED** - Smart TV (183 sightings)

Both devices are smart home products advertising their BLE presence for app connectivity and control.

---

## 9. KEY INSIGHTS

### Data Quality Insights

1. **Service UUID Coverage: LOW (14.7%)**
   - Only 5 out of 34 devices advertise service UUIDs
   - Most devices rely on manufacturer-specific advertisements
   - Service UUIDs are the most valuable new data in this format

2. **Appearance Coverage: NONE (0%)**
   - No devices use GAP Appearance values
   - This field adds little value for device identification in real-world scenarios
   - Service UUIDs are more informative

3. **Manufacturer Identification: MODERATE**
   - 46% unknown manufacturers (but some have identifying names)
   - Apple (26%) and Samsung (15%) are well-represented
   - Custom/proprietary devices (0xFFFF, 0x06E0) present

### Device Type Distribution

| Category | Count | Examples |
|----------|-------|----------|
| Mobile/Wearables (Apple) | 22 | AirPods, iPhones, iPads |
| Smart Home (Samsung) | 2 | Robot vacuum, Smart TV |
| Health/Fitness | 1 | EKG-93-b3-44 |
| IoT/Custom | 3 | PLWF106, FELLOW518F, SHIELD |
| White Noise Device | 1 | Snooz-1B20 |
| Unknown | 5 | Various unnamed devices |

### Traffic Patterns

- **Most active device:** EKG-93-b3-44 (38% of all traffic)
- **Most diverse category:** Apple devices (22 unique devices)
- **Device persistence:** Average 80.7 sightings per device suggests stable environment
- **Capture quality:** ~8 minutes of capture provides good statistical sample

---

## 10. RECOMMENDATIONS

### For Device Identification

1. **Cross-reference unknown devices by name first** - Names like "EKG", "PLWF", "FELLOW" provide strong hints
2. **Service UUIDs are most valuable** when present - `1820` (IP Support) and `FFEE` (Custom) reveal device capabilities
3. **Manufacturer hex can be decoded** - Some devices embed identifiers or status information
4. **MAC address patterns matter** - Public (type 0) vs Random (type 1) indicates device behavior

### For Data Collection

1. **Service UUID collection is working well** - This is the most valuable addition to the format
2. **Appearance values are not useful** - Consider removing this column to simplify data
3. **Focus on manufacturer data parsing** - Apple payload types can be decoded for device identification
4. **Consider adding scan response data** - Would capture additional device information

### For Further Analysis

1. **Investigate EKG-93-b3-44** - Most active device, likely a personal health monitor
2. **Decode Apple payloads fully** - Can identify specific device types (AirPods, iPhones, etc.)
3. **Research SHIELD devices** - Two devices with same custom service suggest a product line
4. **Monitor PLWF106** - High traffic custom device worth investigating

### Specific Service Insights

- **Custom/Proprietary (FFEE):** Detected in PLWF106 - likely custom IoT protocol
- **Internet Protocol Support (1820):** FELLOW518F acting as IP-capable BLE device
- **Unknown Service 3456:** SHIELD devices - may be security/access control related
- **No standard services detected:** No HID (0x1812), Heart Rate (0x180D), or Battery (0x180F) despite likely candidates

---

## SUMMARY

This capture contains **2,744 entries** from **34 unique devices** over **~8 minutes**. The environment appears to be a home/office with:

- Heavy presence of Apple devices (22 devices, 25.8% of traffic)
- Samsung smart home products (robot vacuum, TV)
- One dominant health monitoring device (EKG-93-b3-44)
- Several custom IoT devices with proprietary protocols

**Key finding:** While the new `svc_uuids` column provides valuable data, only 15% of devices actually advertise service UUIDs. The `appearance` column has 0% coverage and adds no value. Device identification relies primarily on:
1. Device names (when present)
2. Manufacturer IDs (when not 0x0000)
3. Service UUIDs (when advertised)
4. Manufacturer hex payload analysis (especially for Apple devices)

The most mysterious device is **EKG-93-b3-44**, accounting for 38% of all traffic but providing minimal identifying information beyond its suggestive name.
