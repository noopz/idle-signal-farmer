# BLE Advertisement Data Parsing - Best Practices Guide

This guide provides comprehensive best practices for parsing BLE advertisement data, based on the ESP-IDF `enc_adv_data_cent` example. These techniques are critical for distinguishing real devices from beacons and implementing robust device filtering.

## 1. Overview

The `enc_adv_data_cent` example demonstrates a BLE central device that:
- Performs passive scanning to discover BLE peripherals
- Parses advertisement data to identify devices advertising specific services
- Filters devices based on advertisement type (connectable vs non-connectable)
- Tracks discovered devices and their capabilities
- Demonstrates both high-level parsing (using NimBLE helpers) and manual TLV parsing

**Key Files:**
- `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c`
- `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/README.md`

## 2. Advertisement Structure: TLV (Type-Length-Value) Format

BLE advertisements use a TLV (Type-Length-Value) format where each data field contains:
- **Length (1 byte)**: Total length of the Type + Value fields (not including the length byte itself)
- **Type (1 byte)**: Advertisement Data Type (AD Type) defining the data format
- **Value (variable)**: The actual data, length = Length - 1

### Common AD Types:
- `0x01`: Flags
- `0x02`: Incomplete List of 16-bit Service UUIDs
- `0x03`: Complete List of 16-bit Service UUIDs
- `0x06`: Incomplete List of 128-bit Service UUIDs
- `0x07`: Complete List of 128-bit Service UUIDs
- `0x08`: Shortened Local Name
- `0x09`: Complete Local Name
- `0xFF`: Manufacturer Specific Data
- `0x31`: Encrypted Advertising Data (as used in the example)

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:232-274`

## 3. Parsing with `ble_hs_adv_parse_fields()`

The NimBLE stack provides `ble_hs_adv_parse_fields()` which automatically parses the advertisement data into a structured format.

### Usage Example:

```c
static int
enc_adv_data_cent_should_connect(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    int rc;

    // Parse the advertisement data
    rc = ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data);
    if (rc != 0) {
        // Parsing failed - malformed advertisement data
        return 0;
    }

    // Now you can access parsed fields:
    // - fields.uuids16 (16-bit service UUIDs)
    // - fields.uuids32 (32-bit service UUIDs)
    // - fields.uuids128 (128-bit service UUIDs)
    // - fields.name (device name)
    // - fields.tx_pwr_lvl (TX power level)
    // - fields.mfg_data (manufacturer data)
    // - fields.flags (advertisement flags)

    return 0;
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:299-302` and `main.c:423-427`

### Available Fields in `ble_hs_adv_fields`:

```c
struct ble_hs_adv_fields {
    uint8_t flags;                    // Advertisement flags
    uint8_t *name;                    // Device name
    uint8_t name_len;                 // Name length
    int8_t tx_pwr_lvl;               // TX power level
    uint8_t *mfg_data;               // Manufacturer specific data
    uint8_t mfg_data_len;            // Manufacturer data length
    ble_uuid_any_t *uuids16;         // Array of 16-bit UUIDs
    uint8_t num_uuids16;             // Number of 16-bit UUIDs
    ble_uuid_any_t *uuids32;         // Array of 32-bit UUIDs
    uint8_t num_uuids32;             // Number of 32-bit UUIDs
    ble_uuid_any_t *uuids128;        // Array of 128-bit UUIDs
    uint8_t num_uuids128;            // Number of 128-bit UUIDs
    // ... additional fields
};
```

## 4. Manual TLV Parsing

For custom AD types or when you need low-level access to the raw advertisement data, manual TLV parsing is required.

### Manual Parsing Pattern:

```c
static int
enc_adv_data_cent_decrypt(uint8_t length_data, const uint8_t *data, const uint8_t *peer_addr)
{
    uint8_t op;          // AD Type
    uint8_t len;         // Length field
    uint8_t offset = 0;  // Current position in data buffer

    // Iterate through all TLV entries
    while (offset < length_data) {
        len = data[offset];              // Read length byte
        op = data[offset + 1];           // Read type byte

        // Process based on AD Type
        switch (op) {
            case BLE_GAP_ENC_ADV_DATA:  // 0x31 - Encrypted data
                // Value starts at offset + 2, length is 'len' bytes
                uint8_t *value = (uint8_t *)(data + offset + 2);
                // Process the encrypted data
                // ...
                break;

            default:
                // Unknown or unhandled AD type
                break;
        }

        // Move to next TLV entry: skip length byte + length
        offset += len + 1;
    }

    return 0;
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:222-276`

### Key Points:
- **Always validate**: Check that `offset < length_data` to prevent buffer overflows
- **Length includes Type**: The length byte includes the Type field (1 byte) + Value field
- **Value offset**: Value data starts at `offset + 2` (skip length + type bytes)
- **Value length**: Value length = `len - 1` (subtract 1 for the type byte)
- **Increment**: Move to next entry with `offset += len + 1`

## 5. Filtering by Advertisement Type

Different advertisement types indicate different device capabilities. Filtering by advertisement type is crucial for distinguishing connectable devices from beacons.

### Advertisement Event Types:

```c
// Connectable advertisements (devices you can connect to)
#define BLE_HCI_ADV_RPT_EVTYPE_ADV_IND       0  // Connectable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_DIR_IND       1  // Connectable directed

// Non-connectable advertisements (beacons, sensors)
#define BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND      2  // Scannable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND   3  // Non-connectable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP      4  // Scan response
```

### Filtering Implementation:

```c
static int
enc_adv_data_cent_should_connect(const struct ble_gap_disc_desc *disc)
{
    // Only process connectable advertisements
    // This filters out beacons and non-connectable devices
    if (disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
        disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
        return 0;  // Ignore non-connectable advertisements
    }

    // Continue processing connectable devices
    // ...
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:294-297`

### Best Practices:
- **Filter early**: Check advertisement type before parsing to save CPU cycles
- **Connectable = Real devices**: Generally, connectable advertisements indicate interactive devices
- **Non-connectable = Beacons**: Beacons typically use `BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND`
- **Consider scan responses**: Some devices send additional data in scan responses (`BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP`)

## 6. UUID-based Device Identification

Service UUIDs in advertisements indicate the services a device offers. This is the primary method for identifying device types.

### Searching for Specific Service UUIDs:

```c
static int
enc_adv_data_cent_should_connect(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    int rc;

    // Parse advertisement data
    rc = ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data);
    if (rc != 0) {
        return 0;
    }

    // Search for specific 16-bit UUID (custom service 0x2C01)
    for (int i = 0; i < fields.num_uuids16; i++) {
        if (ble_uuid_u16(&fields.uuids16[i].u) == 0x2C01) {
            // Device advertises our target service
            ESP_LOGI(TAG, "Found device with custom service 0x2C01");
            return 1;
        }
    }

    return 0;  // Device doesn't advertise target service
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:326-350`

### UUID Types and Usage:

**16-bit UUIDs** (Bluetooth SIG standardized):
- `0x180F`: Battery Service
- `0x180A`: Device Information Service
- `0x1800`: Generic Access Profile (GAP)
- `0x1801`: Generic Attribute Profile (GATT)

**128-bit UUIDs** (Custom services):
```c
// Search for 128-bit UUID
for (int i = 0; i < fields.num_uuids128; i++) {
    uint8_t custom_uuid[16] = {
        0x12, 0x34, 0x56, 0x78, 0x90, 0xAB, 0xCD, 0xEF,
        0x12, 0x34, 0x56, 0x78, 0x90, 0xAB, 0xCD, 0xEF
    };

    if (memcmp(fields.uuids128[i].u128.value, custom_uuid, 16) == 0) {
        // Found matching 128-bit UUID
        return 1;
    }
}
```

### Best Practices:
- **Check UUID presence**: Always verify `num_uuids16 > 0` before accessing the array
- **Multiple UUIDs**: Devices often advertise multiple service UUIDs
- **Complete vs Incomplete**: Both complete and incomplete UUID lists should be checked
- **UUID endianness**: Be aware of byte order when comparing UUIDs

## 7. Manufacturer Data Parsing

Manufacturer-specific data is critical for identifying device manufacturers (e.g., Apple devices). This AD type uses company identifier codes assigned by the Bluetooth SIG.

### Manufacturer Data Format:

```
[Length] [Type=0xFF] [Company ID Low] [Company ID High] [Manufacturer Data...]
```

- **Company ID**: 2 bytes (little-endian)
  - Apple: `0x004C` (76 decimal)
  - Microsoft: `0x0006` (6 decimal)
  - Samsung: `0x0075` (117 decimal)

### Parsing Manufacturer Data:

```c
static bool
is_apple_device(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    int rc;

    rc = ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data);
    if (rc != 0) {
        return false;
    }

    // Check if manufacturer data is present
    if (fields.mfg_data != NULL && fields.mfg_data_len >= 2) {
        // Extract company ID (little-endian)
        uint16_t company_id = fields.mfg_data[0] | (fields.mfg_data[1] << 8);

        if (company_id == 0x004C) {  // Apple's company ID
            ESP_LOGI(TAG, "Apple device detected");

            // Parse Apple-specific data
            // Apple iBeacon: Type = 0x02, Length = 0x15
            if (fields.mfg_data_len >= 4) {
                uint8_t apple_type = fields.mfg_data[2];
                uint8_t apple_len = fields.mfg_data[3];

                if (apple_type == 0x02 && apple_len == 0x15) {
                    ESP_LOGI(TAG, "Apple iBeacon detected");
                    // iBeacon data starts at fields.mfg_data[4]
                    // UUID (16 bytes), Major (2 bytes), Minor (2 bytes), TX Power (1 byte)
                }
            }

            return true;
        }
    }

    return false;
}
```

### Manual Manufacturer Data Parsing:

```c
// Manual parsing of manufacturer data from raw advertisement
static uint16_t
parse_manufacturer_id(const uint8_t *data, uint8_t length_data)
{
    uint8_t offset = 0;

    while (offset < length_data) {
        uint8_t len = data[offset];
        uint8_t type = data[offset + 1];

        if (type == 0xFF) {  // Manufacturer Specific Data
            if (len >= 3) {  // Ensure we have at least company ID
                uint16_t company_id = data[offset + 2] | (data[offset + 3] << 8);
                return company_id;
            }
        }

        offset += len + 1;
    }

    return 0xFFFF;  // No manufacturer data found
}
```

### Apple-Specific Advertisement Types:

Apple devices may advertise various data types in manufacturer data:
- **iBeacon** (`0x02`): Proximity beacons
- **AirDrop** (`0x05`): File sharing
- **AirPlay** (`0x09`): Media streaming
- **Nearby** (`0x10`): Continuity features
- **Find My** (`0x12`): Find My network

### Best Practices:
- **Always check length**: Verify `mfg_data_len >= 2` before accessing company ID
- **Little-endian**: Company ID is stored in little-endian format
- **Variable length**: Manufacturer data can vary in length
- **Filter beacons**: iBeacons are typically non-connectable (`BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND`)
- **Combine filters**: Use manufacturer ID + advertisement type for robust filtering

## 8. Device Tracking

Tracking discovered devices prevents duplicate processing and enables state management across multiple advertisements.

### Device Tracking Implementation:

```c
// Device tracking structure
struct km_peer {
    uint8_t peer_addr[6];           // Device MAC address
    bool key_material_exist;        // State flag
};

static int counter = 0;
static struct km_peer kmp[CONFIG_BT_NIMBLE_MAX_CONNECTIONS + 1] = {0};

// Find device by address
static int
enc_adv_data_find_peer(const uint8_t *peer_addr)
{
    for (int i = 0; i <= CONFIG_BT_NIMBLE_MAX_CONNECTIONS; i++) {
        if (memcmp(peer_addr, &kmp[i].peer_addr, PEER_ADDR_VAL_SIZE) == 0) {
            return i;  // Found at index i
        }
    }
    return -1;  // Not found
}

// Add new device or retrieve existing
static int
add_or_get_peer(const uint8_t *peer_addr)
{
    // Check if already tracked
    int idx = enc_adv_data_find_peer(peer_addr);
    if (idx != -1) {
        ESP_LOGI(TAG, "Peer already tracked");
        return idx;
    }

    // Add new peer
    ESP_LOGI(TAG, "Adding new peer: %02X:%02X:%02X:%02X:%02X:%02X",
             peer_addr[0], peer_addr[1], peer_addr[2],
             peer_addr[3], peer_addr[4], peer_addr[5]);

    memcpy(&kmp[counter].peer_addr, peer_addr, PEER_ADDR_VAL_SIZE);
    int current = counter;

    counter++;
    if (counter > CONFIG_BT_NIMBLE_MAX_CONNECTIONS) {
        counter = 0;  // Wrap around
    }

    return current;
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:30-61` and `main.c:328-340`

### Address Filtering:

```c
static bool
should_process_device(const struct ble_gap_disc_desc *disc)
{
    // Filter by specific address (from config)
    if (strlen(CONFIG_EXAMPLE_PEER_ADDR) &&
        strncmp(CONFIG_EXAMPLE_PEER_ADDR, "ADDR_ANY", 8) != 0) {

        uint8_t target_addr[6];
        uint32_t addr_parts[6];

        // Parse address from string format "AA:BB:CC:DD:EE:FF"
        sscanf(CONFIG_EXAMPLE_PEER_ADDR, "%lx:%lx:%lx:%lx:%lx:%lx",
               &addr_parts[5], &addr_parts[4], &addr_parts[3],
               &addr_parts[2], &addr_parts[1], &addr_parts[0]);

        // Convert to bytes
        for (int i = 0; i < 6; i++) {
            target_addr[i] = (uint8_t)addr_parts[i];
        }

        // Compare addresses
        if (memcmp(target_addr, disc->addr.val, 6) != 0) {
            return false;  // Not the target device
        }
    }

    return true;  // Process this device
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:304-319`

### Best Practices:
- **Deduplication**: Use `disc_params.filter_duplicates = 1` to reduce duplicate advertisements (line 199)
- **MAC address tracking**: Track devices by their 6-byte MAC address
- **Circular buffer**: Use wraparound indexing for fixed-size tracking arrays
- **State management**: Store device-specific state (e.g., connection status, capabilities)
- **RSSI tracking**: Monitor signal strength to detect device proximity changes
- **Timeout handling**: Remove stale devices that haven't been seen recently

## 9. Complete Filtering Example

Combining all techniques for robust device filtering:

```c
static bool
should_connect_to_device(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    int rc;

    // 1. Filter by advertisement type (connectable only)
    if (disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
        disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
        ESP_LOGD(TAG, "Ignoring non-connectable advertisement");
        return false;
    }

    // 2. Parse advertisement data
    rc = ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data);
    if (rc != 0) {
        ESP_LOGW(TAG, "Failed to parse advertisement data");
        return false;
    }

    // 3. Filter out Apple beacons (manufacturer data check)
    if (fields.mfg_data != NULL && fields.mfg_data_len >= 2) {
        uint16_t company_id = fields.mfg_data[0] | (fields.mfg_data[1] << 8);

        if (company_id == 0x004C) {  // Apple
            // Check for iBeacon
            if (fields.mfg_data_len >= 4 &&
                fields.mfg_data[2] == 0x02 &&
                fields.mfg_data[3] == 0x15) {
                ESP_LOGD(TAG, "Ignoring Apple iBeacon");
                return false;
            }

            // Additional Apple beacon types can be filtered here
        }
    }

    // 4. Filter by service UUID (look for target service)
    bool has_target_service = false;
    for (int i = 0; i < fields.num_uuids16; i++) {
        uint16_t uuid = ble_uuid_u16(&fields.uuids16[i].u);

        if (uuid == 0x2C01) {  // Custom service UUID
            has_target_service = true;
            break;
        }
    }

    if (!has_target_service) {
        ESP_LOGD(TAG, "Device doesn't advertise target service");
        return false;
    }

    // 5. Check if device is already tracked
    int peer_idx = enc_adv_data_find_peer(disc->addr.val);
    if (peer_idx == -1) {
        // New device - add to tracking list
        peer_idx = add_or_get_peer(disc->addr.val);
        ESP_LOGI(TAG, "New device found: %s", addr_str(disc->addr.val));
    } else {
        ESP_LOGD(TAG, "Known device: %s", addr_str(disc->addr.val));
    }

    // 6. Check RSSI threshold (optional)
    if (disc->rssi < -80) {  // Device too far away
        ESP_LOGD(TAG, "Device RSSI too weak: %d", disc->rssi);
        return false;
    }

    ESP_LOGI(TAG, "Device passes all filters: %s", addr_str(disc->addr.val));
    return true;
}
```

## 10. Code References

### Key Functions and Line Numbers:

| Function | Purpose | Location |
|----------|---------|----------|
| `enc_adv_data_cent_gap_event()` | Main GAP event handler | `main.c:415-568` |
| `enc_adv_data_cent_should_connect()` | Advertisement filtering logic | `main.c:284-350` |
| `enc_adv_data_cent_decrypt()` | Manual TLV parsing example | `main.c:222-276` |
| `enc_adv_data_find_peer()` | Device tracking lookup | `main.c:30-38` |
| `enc_adv_data_cent_scan()` | Scan configuration | `main.c:183-219` |
| `enc_adv_data_cent_connect_if_interesting()` | Connection decision | `main.c:358-398` |

### Important Constants:

| Constant | Value | Purpose | Location |
|----------|-------|---------|----------|
| `BLE_HCI_ADV_RPT_EVTYPE_ADV_IND` | 0 | Connectable undirected | `main.c:294` |
| `BLE_HCI_ADV_RPT_EVTYPE_DIR_IND` | 1 | Connectable directed | `main.c:295` |
| `BLE_GAP_ENC_ADV_DATA` | 0x31 | Encrypted adv data type | `main.c:238` |
| `PEER_ADDR_VAL_SIZE` | 6 | MAC address size | `main.c:33` |

### Scan Configuration:

```c
// Scan parameters (line 183-219)
struct ble_gap_disc_params disc_params = {
    .filter_duplicates = 1,  // Filter duplicate advertisements
    .passive = 1,            // Passive scan (no scan requests)
    .itvl = 0,              // Use default interval
    .window = 0,            // Use default window
    .filter_policy = 0,     // Accept all advertisements
    .limited = 0            // General discovery mode
};
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_enc_adv_data/enc_adv_data_cent/main/main.c:186-211`

## Summary

This guide covers essential techniques for robust BLE advertisement parsing:

1. **Use `ble_hs_adv_parse_fields()`** for standard fields (UUIDs, names, manufacturer data)
2. **Manual TLV parsing** for custom AD types and low-level access
3. **Filter by advertisement type** to distinguish connectable devices from beacons
4. **Search service UUIDs** to identify device capabilities
5. **Parse manufacturer data** to filter by vendor (critical for Apple devices)
6. **Track discovered devices** to manage state and prevent duplicates
7. **Combine multiple filters** for robust device identification

By applying these techniques, you can effectively distinguish between real interactive devices and beacons, filter by manufacturer, and implement sophisticated device discovery logic.
