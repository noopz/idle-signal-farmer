# BLE 5.0 Extended Advertising and PHY Selection Best Practices Guide

## Table of Contents
1. [Overview: BLE 5.0 Extended Advertising vs Legacy Advertising](#overview)
2. [Extended Discovery: Scanning for Extended Advertisements](#extended-discovery)
3. [PHY Types: 1M, 2M, and Coded PHY](#phy-types)
4. [Extended Advertisement Events](#extended-advertisement-events)
5. [PHY Information for Fingerprinting](#phy-information-for-fingerprinting)
6. [Long Range with Coded PHY](#long-range-with-coded-phy)
7. [GATT Service Discovery Workflow](#gatt-service-discovery-workflow)
8. [Code Snippets and Examples](#code-snippets-and-examples)

---

## 1. Overview: BLE 5.0 Extended Advertising vs Legacy Advertising {#overview}

### Legacy Advertising (BLE 4.x)
- **Max Payload**: 31 bytes
- **PHY Support**: 1M PHY only
- **Event Type**: `BLE_GAP_EVENT_DISC` (regular discovery)
- **Use Case**: Simple, short-range advertising with minimal data

### Extended Advertising (BLE 5.0+)
- **Max Payload**: Up to 254 bytes (or even 1650 bytes with chaining)
- **PHY Support**: 1M, 2M, and Coded PHY
- **Event Type**: `BLE_GAP_EVENT_EXT_DISC` (extended discovery)
- **Additional Features**:
  - Multiple advertising sets
  - Periodic advertising
  - Better channel selection
  - PHY-specific advertising
  - Extended range with Coded PHY

**Key Differences**:
- Extended advertising provides more data capacity and PHY flexibility
- Extended advertising is required for 2M and Coded PHY
- Legacy advertising is simpler but more limited
- Both can coexist, but extended advertising is preferred for BLE 5.0+ devices

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/README.md:1-20`

---

## 2. Extended Discovery: Scanning for Extended Advertisements {#extended-discovery}

### Setting Up Extended Discovery Scanning

To scan for extended advertisements, configure standard discovery parameters and handle the `BLE_GAP_EVENT_EXT_DISC` event:

```c
static void blecent_scan(void)
{
    uint8_t own_addr_type;
    struct ble_gap_disc_params disc_params = {0};
    int rc;

    // Determine address type
    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "error determining address type; rc=%d\n", rc);
        return;
    }

    // Configure discovery parameters
    disc_params.filter_duplicates = 1;  // Filter repeated advertisements
    disc_params.passive = 1;             // Passive scan (no scan requests)
    disc_params.itvl = 0;                // Use defaults
    disc_params.window = 0;
    disc_params.filter_policy = 0;
    disc_params.limited = 0;

    // Start discovery - this works for both legacy and extended advertising
    rc = ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &disc_params,
                      blecent_gap_event, NULL);
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "Error initiating GAP discovery procedure; rc=%d\n", rc);
    }
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:186-223`

### Key Parameters

| Parameter | Value | Description |
|-----------|-------|-------------|
| `filter_duplicates` | 1 | Filters repeated advertisements from same device |
| `passive` | 1 | Doesn't send scan requests (lower power) |
| `itvl` | 0 | Scan interval (0 = use defaults) |
| `window` | 0 | Scan window (0 = use defaults) |
| `filter_policy` | 0 | Accept all advertisements |

**Note**: The same `ble_gap_disc()` function works for both legacy and extended advertising. The host stack automatically handles extended advertisements when available.

---

## 3. PHY Types: 1M, 2M, and Coded PHY {#phy-types}

### Overview of PHY Types

BLE 5.0 supports three physical layer (PHY) types, each with different characteristics:

### 1M PHY (Default)
- **Data Rate**: 1 Mbps
- **Range**: Standard (typically 10-30m indoors)
- **Power Consumption**: Standard
- **Compatibility**: All BLE devices (4.0+)
- **Use Case**: Default choice for general-purpose BLE communication
- **Mask Constant**: `BLE_HCI_LE_PHY_1M_PREF_MASK`

**When to Use**:
- Maximum compatibility with older devices
- Balanced power consumption and range
- General-purpose applications

### 2M PHY (High Throughput)
- **Data Rate**: 2 Mbps
- **Range**: Slightly reduced compared to 1M
- **Power Consumption**: Lower per bit (faster transmission = less time transmitting)
- **Compatibility**: BLE 5.0+ only
- **Use Case**: High-throughput data transfer over short distances
- **Mask Constant**: `BLE_HCI_LE_PHY_2M_PREF_MASK`

**When to Use**:
- Need high data transfer rates
- Short-range communication (same room)
- Firmware updates, bulk data transfer
- Lower latency requirements

### Coded PHY (Long Range)
- **Data Rate**: 125 kbps or 500 kbps
- **Range**: Extended (up to 4x the range of 1M PHY, potentially 100m+ outdoors)
- **Power Consumption**: Higher per bit (longer transmission time)
- **Compatibility**: BLE 5.0+ with Coded PHY support
- **Use Case**: Long-range IoT, outdoor sensors, industrial applications
- **Mask Constant**: `BLE_HCI_LE_PHY_CODED_PREF_MASK`

**When to Use**:
- Long-range communication required
- Outdoor or large indoor spaces
- IoT sensors in difficult-to-reach locations
- Reliability more important than speed

### PHY Comparison Table

| Feature | 1M PHY | 2M PHY | Coded PHY |
|---------|--------|--------|-----------|
| Data Rate | 1 Mbps | 2 Mbps | 125/500 kbps |
| Range | Standard | Shorter | Extended (4x) |
| Power/Bit | Medium | Low | High |
| Compatibility | All BLE | BLE 5.0+ | BLE 5.0+ |
| Best For | General use | High throughput | Long range |

### Setting Default PHY Preference

Before establishing a connection, you can set the preferred PHY for both TX and RX:

```c
void set_default_le_phy(uint8_t tx_phys_mask, uint8_t rx_phys_mask)
{
    int rc = ble_gap_set_prefered_default_le_phy(tx_phys_mask, rx_phys_mask);
    if (rc == 0) {
        MODLOG_DFLT(INFO, "Default LE PHY set successfully; tx_phy = %d, rx_phy = %d",
                    tx_phys_mask, rx_phys_mask);
    } else {
        MODLOG_DFLT(ERROR, "Failed to set default LE PHY");
    }
}

// Example: Support all PHYs
uint8_t all_phy = BLE_HCI_LE_PHY_1M_PREF_MASK |
                  BLE_HCI_LE_PHY_2M_PREF_MASK |
                  BLE_HCI_LE_PHY_CODED_PREF_MASK;
set_default_le_phy(all_phy, all_phy);
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:171-181`

---

## 4. Extended Advertisement Events {#extended-advertisement-events}

### BLE_GAP_EVENT_EXT_DISC Event Structure

Extended discovery events contain significantly more information than legacy discovery events:

```c
struct ble_gap_ext_disc_desc {
    uint8_t props;              // Advertisement properties
    uint8_t data_status;        // Data status (complete, incomplete, truncated)
    uint8_t legacy_event_type;  // Legacy event type for compatibility
    ble_addr_t addr;            // Advertiser address
    int8_t rssi;                // Received signal strength
    int8_t tx_power;            // Transmit power
    uint8_t sid;                // Advertising set ID
    uint8_t prim_phy;           // Primary PHY used for advertising
    uint8_t sec_phy;            // Secondary PHY (for extended advertising)
    uint16_t periodic_adv_itvl; // Periodic advertising interval
    uint16_t length_data;       // Length of advertising data
    uint8_t *data;              // Pointer to advertising data
    ble_addr_t direct_addr;     // Direct address (for directed advertising)
};
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/common/nimble_central_utils/misc.c:101-110`

### Handling Extended Discovery Events

```c
static int blecent_gap_event(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_EXT_DISC:
        // An extended advertisement was received
        ext_print_adv_report(&event->ext_disc);

        // Check if we should connect to this advertiser
        blecent_connect_if_interesting(&event->ext_disc);
        return 0;

    case BLE_GAP_EVENT_DISC_COMPLETE:
        MODLOG_DFLT(INFO, "discovery complete; reason=%d\n",
                    event->disc_complete.reason);
        return 0;

    // ... other events
    }
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:451-457`

### Printing Extended Advertisement Data

```c
void ext_print_adv_report(const void *param)
{
    const struct ble_gap_ext_disc_desc *disc = (struct ble_gap_ext_disc_desc *)param;

    // Print properties and status
    MODLOG_DFLT(DEBUG, "props=%d data_status=%d legacy_event_type=%d",
                disc->props, disc->data_status, disc->legacy_event_type);

    // Print address
    print_addr(disc->addr.val, "address");

    // Print signal information
    MODLOG_DFLT(DEBUG, "rssi=%d tx_power=%d", disc->rssi, disc->tx_power);

    // Print PHY information
    MODLOG_DFLT(DEBUG, "sid=%d prim_phy=%d sec_phy=%d",
                disc->sid, disc->prim_phy, disc->sec_phy);

    // Print periodic advertising info
    MODLOG_DFLT(DEBUG, "periodic_adv_itvl=%d length_data=%d",
                disc->periodic_adv_itvl, disc->length_data);

    print_addr(disc->direct_addr.val, "direct address");
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/common/nimble_central_utils/misc.c:100-110`

### Key Differences: Extended vs Legacy Events

| Field | Extended Event | Legacy Event |
|-------|----------------|--------------|
| Event Type | `BLE_GAP_EVENT_EXT_DISC` | `BLE_GAP_EVENT_DISC` |
| Max Data Length | 254+ bytes | 31 bytes |
| PHY Information | `prim_phy`, `sec_phy` | Not available |
| TX Power | Available | Not always available |
| SID | Available | Not available |
| Data Status | Complete/Incomplete/Truncated | Always complete |

---

## 5. PHY Information for Fingerprinting {#phy-information-for-fingerprinting}

### Using PHY Capabilities to Identify Device Types

Extended advertising provides PHY information that can be used to fingerprint or classify devices:

### Primary PHY (`prim_phy`)
- **Value 1**: 1M PHY - Standard BLE 4.x compatible advertising
- **Value 3**: Coded PHY - BLE 5.0+ long-range advertising

**Note**: Primary advertising is always on 1M or Coded PHY (never 2M)

### Secondary PHY (`sec_phy`)
- **Value 1**: 1M PHY
- **Value 2**: 2M PHY - High-throughput capable device
- **Value 3**: Coded PHY - Long-range capable device

### Device Fingerprinting Examples

```c
static void analyze_phy_capabilities(const struct ble_gap_ext_disc_desc *disc)
{
    // Check for high-throughput capable devices
    if (disc->sec_phy == 2) {
        MODLOG_DFLT(INFO, "Device supports 2M PHY - likely BLE 5.0+ with high-throughput");
    }

    // Check for long-range capable devices
    if (disc->prim_phy == 3 || disc->sec_phy == 3) {
        MODLOG_DFLT(INFO, "Device supports Coded PHY - long-range IoT device");
    }

    // Legacy device detection
    if (disc->legacy_event_type != 0) {
        MODLOG_DFLT(INFO, "Device using legacy advertising - likely BLE 4.x");
    }

    // Check advertising set ID for multi-advertising devices
    if (disc->sid > 0) {
        MODLOG_DFLT(INFO, "Device using advertising sets - BLE 5.0+ multi-advertiser");
    }
}
```

### Device Classification Matrix

| Primary PHY | Secondary PHY | Legacy Event | Device Type |
|-------------|---------------|--------------|-------------|
| 1 | 0 | Non-zero | BLE 4.x Legacy Device |
| 1 | 1 | 0 | BLE 5.0+ (1M only) |
| 1 | 2 | 0 | BLE 5.0+ High Throughput |
| 1 | 3 | 0 | BLE 5.0+ Long Range |
| 3 | 1/2/3 | 0 | BLE 5.0+ Long Range Primary |

### Practical Fingerprinting Use Cases

1. **Pokemon Go Plus Device Detection**:
   - Look for specific service UUIDs in advertising data
   - Check PHY capabilities to distinguish between device generations
   - Use TX power levels to estimate proximity

2. **Security Applications**:
   - Identify devices using legacy vs extended advertising
   - Detect spoofed devices by comparing PHY capabilities with expected values
   - Monitor for devices switching PHYs unexpectedly

3. **Network Optimization**:
   - Group devices by PHY capabilities
   - Prioritize high-throughput connections for bulk data transfer
   - Use Coded PHY for distant sensors

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:451-457`

---

## 6. Long Range with Coded PHY {#long-range-with-coded-phy}

### Understanding Coded PHY

Coded PHY uses Forward Error Correction (FEC) to achieve extended range at the cost of data rate:

- **S=2 Coding**: 500 kbps, ~2x range improvement
- **S=8 Coding**: 125 kbps, ~4x range improvement

### When to Use Coded PHY

**Ideal Use Cases**:
- Outdoor IoT sensors
- Industrial environments with obstacles
- Large warehouses or campuses
- Agricultural/environmental monitoring
- Asset tracking across large areas

**Not Recommended For**:
- High-frequency data updates
- Streaming applications
- Battery-constrained devices (uses more power per bit)
- Short-range applications (use 1M or 2M instead)

### Establishing Connections on Coded PHY

#### Method 1: Set Default PHY Before Connection

```c
// In your sync callback (when BLE stack is ready)
static void blecent_on_sync(void)
{
    int rc;

    // Set current PHY preference to Coded PHY
    s_current_phy = BLE_HCI_LE_PHY_CODED_PREF_MASK;

    // Set default PHY to Coded
    set_default_le_phy(BLE_HCI_LE_PHY_CODED_PREF_MASK,
                       BLE_HCI_LE_PHY_CODED_PREF_MASK);

    // Start scanning (will prefer Coded PHY connections)
    blecent_scan();
}
```

#### Method 2: Direct Connection on Coded PHY

Use `ble_gap_ext_connect()` to explicitly connect on a specific PHY:

```c
// Direct connection on Coded PHY
rc = ble_gap_ext_connect(own_addr_type,        // Own address type
                         &peer_addr,           // Peer address
                         30000,                // Connection timeout (ms)
                         BLE_HCI_LE_PHY_CODED_PREF_MASK,  // PHY mask
                         NULL,                 // Connection parameters (NULL = defaults)
                         NULL,                 // Scan parameters (NULL = defaults)
                         NULL,                 // Connect parameters (NULL = defaults)
                         blecent_gap_event,    // Event callback
                         NULL);                // Callback argument

if (rc != 0) {
    MODLOG_DFLT(ERROR, "Failed to connect on Coded PHY; rc=%d\n", rc);
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:434-443`

### Verifying Coded PHY Connection

After connection establishment, verify the PHY being used:

```c
case BLE_GAP_EVENT_CONNECT:
    if (event->connect.status == 0) {
        // Connection successfully established
        switch (s_current_phy) {
        case BLE_HCI_LE_PHY_1M_PREF_MASK:
            MODLOG_DFLT(INFO, "Connection established on 1M PHY");
            break;

        case BLE_HCI_LE_PHY_2M_PREF_MASK:
        case BLE_HCI_LE_PHY_1M_PREF_MASK | BLE_HCI_LE_PHY_2M_PREF_MASK:
            MODLOG_DFLT(INFO, "Connection established on 2M PHY");
            break;

        case BLE_HCI_LE_PHY_CODED_PREF_MASK:
            MODLOG_DFLT(INFO, "Connection established on Coded PHY");
            break;
        }
    }
    break;
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:364-377`

### Sequential PHY Testing Pattern

The phy_cent example demonstrates testing all PHYs sequentially:

```c
case BLE_GAP_EVENT_DISCONNECT:
    // After disconnect, try next PHY
    switch (s_current_phy) {
    case BLE_HCI_LE_PHY_1M_PREF_MASK:
        // Next: Try 2M PHY
        s_current_phy = BLE_HCI_LE_PHY_2M_PREF_MASK;
        break;

    case BLE_HCI_LE_PHY_2M_PREF_MASK:
        // Next: Try Coded PHY
        s_current_phy = BLE_HCI_LE_PHY_CODED_PREF_MASK;
        break;

    case BLE_HCI_LE_PHY_CODED_PREF_MASK:
        // All PHYs tested, done
        return 0;
    }

    vTaskDelay(200);  // Small delay before reconnecting

    // Reconnect on the new PHY
    if (s_current_phy == BLE_HCI_LE_PHY_CODED_PREF_MASK) {
        ble_gap_ext_connect(0, &conn_addr, 30000,
                           BLE_HCI_LE_PHY_CODED_PREF_MASK,
                           NULL, NULL, NULL, blecent_gap_event, NULL);
    }
    // ... similar for 2M PHY
    break;
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:416-444`

### Coded PHY Performance Considerations

| Metric | 1M PHY | Coded PHY (S=2) | Coded PHY (S=8) |
|--------|--------|-----------------|-----------------|
| Data Rate | 1 Mbps | 500 kbps | 125 kbps |
| Range | 1x | ~2x | ~4x |
| Power/Bit | 1x | ~2x | ~8x |
| Connection Time | Fast | Slower | Slowest |
| GATT Operations | Standard | Slower | Much slower |

**Important Notes**:
- Coded PHY increases connection establishment time
- GATT operations take longer (see example output: ~100ms vs ~50ms per operation)
- Both devices must support Coded PHY
- Extended advertising required for Coded PHY

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/README.md:58-197`

---

## 7. GATT Service Discovery Workflow {#gatt-service-discovery-workflow}

### Complete Workflow: Scanning → Connecting → Service Discovery

This section demonstrates the complete workflow from scanning to GATT service enumeration.

### Step 1: Initialize and Start Scanning

```c
void app_main(void)
{
    // Initialize NVS for PHY calibration data
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize NimBLE
    ret = nimble_port_init();
    if (ret != ESP_OK) {
        MODLOG_DFLT(ERROR, "Failed to init nimble %d\n", ret);
        return;
    }

    // Configure callbacks
    ble_hs_cfg.reset_cb = blecent_on_reset;
    ble_hs_cfg.sync_cb = blecent_on_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    // Initialize peer tracking (for service discovery)
    rc = peer_init(MYNEWT_VAL(BLE_MAX_CONNECTIONS), 64, 64, 64, 64);
    assert(rc == 0);

    // Start the BLE host task
    nimble_port_freertos_init(blecent_host_task);
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:533-574`

### Step 2: Filter and Connect to Interesting Devices

```c
static int ext_blecent_should_connect(const struct ble_gap_ext_disc_desc *disc)
{
    int offset = 0;
    int ad_struct_len = 0;

    // Check if device is connectable
    if (disc->legacy_event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
        disc->legacy_event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
        return 0;
    }

    // Optional: Filter by address
    if (strlen(CONFIG_EXAMPLE_PEER_ADDR) &&
        (strncmp(CONFIG_EXAMPLE_PEER_ADDR, "ADDR_ANY", strlen("ADDR_ANY")) != 0)) {
        // Parse and compare address
        // ... address comparison code ...
        if (memcmp(test_addr, disc->addr.val, sizeof(disc->addr.val)) != 0) {
            return 0;
        }
    }

    // Check for specific service UUID in advertising data
    // Example: Looking for LE PHY UUID (0xABF2)
    do {
        ad_struct_len = disc->data[offset];
        if (!ad_struct_len) {
            break;
        }

        // Search for 16-bit UUID list (type 0x03)
        if (disc->data[offset] == 0x03 && disc->data[offset + 1] == 0x03) {
            // Check for LE PHY UUID
            if (disc->data[offset + 2] == 0xAB && disc->data[offset + 3] == 0xF2) {
                return 1;  // Found the service we're looking for
            }
        }

        offset += ad_struct_len + 1;
    } while (offset < disc->length_data);

    return 0;
}

static void blecent_connect_if_interesting(void *disc)
{
    struct ble_gap_ext_disc_desc *ext_disc = (struct ble_gap_ext_disc_desc *)disc;

    // Check if we should connect
    if (!ext_blecent_should_connect(ext_disc)) {
        return;
    }

    // Stop scanning before connecting (if required)
#if !(MYNEWT_VAL(BLE_HOST_ALLOW_CONNECT_WITH_SCAN))
    rc = ble_gap_disc_cancel();
    if (rc != 0) {
        MODLOG_DFLT(DEBUG, "Failed to cancel scan; rc=%d\n", rc);
        return;
    }
#endif

    // Connect to the device
    rc = ble_gap_connect(own_addr_type, &ext_disc->addr, 30000, NULL,
                         blecent_gap_event, NULL);
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "Error: Failed to connect; rc=%d\n", rc);
        return;
    }
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:230-336`

### Step 3: Handle Connection and Start Service Discovery

```c
case BLE_GAP_EVENT_CONNECT:
    if (event->connect.status == 0) {
        // Connection successfully established
        rc = ble_gap_conn_find(event->connect.conn_handle, &desc);
        assert(rc == 0);
        print_conn_desc(&desc);

        // Add peer to tracking list
        rc = peer_add(event->connect.conn_handle);
        if (rc != 0) {
            MODLOG_DFLT(ERROR, "Failed to add peer; rc=%d\n", rc);
            return 0;
        }

        // Start service discovery
        rc = peer_disc_all(event->connect.conn_handle,
                          blecent_on_disc_complete, NULL);
        if (rc != 0) {
            MODLOG_DFLT(ERROR, "Failed to discover services; rc=%d\n", rc);
            return 0;
        }
    } else {
        // Connection failed, resume scanning
        MODLOG_DFLT(ERROR, "Error: Connection failed; status=%d\n",
                    event->connect.status);
        blecent_scan();
    }
    break;
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:359-405`

### Step 4: Service Discovery Completion

```c
static void blecent_on_disc_complete(const struct peer *peer, int status, void *arg)
{
    if (status != 0) {
        // Service discovery failed
        MODLOG_DFLT(ERROR, "Error: Service discovery failed; status=%d conn_handle=%d\n",
                    status, peer->conn_handle);
        ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        return;
    }

    // Service discovery completed successfully
    MODLOG_DFLT(INFO, "Service discovery complete; status=%d conn_handle=%d\n",
                status, peer->conn_handle);

    // Now we have a complete list of services, characteristics, and descriptors
    // Proceed with GATT operations
    blecent_read(peer);
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:146-169`

### Step 5: GATT Read Operation

```c
static void blecent_read(const struct peer *peer)
{
    const struct peer_chr *chr;
    int rc;

    // Find the characteristic we want to read
    chr = peer_chr_find_uuid(peer,
                             BLE_UUID16_DECLARE(LE_PHY_UUID16),      // Service UUID
                             BLE_UUID16_DECLARE(LE_PHY_CHR_UUID16)); // Characteristic UUID
    if (chr == NULL) {
        MODLOG_DFLT(ERROR, "Error: Peer doesn't support the characteristic\n");
        goto err;
    }

    // Perform the read
    rc = ble_gattc_read(peer->conn_handle, chr->chr.val_handle,
                        blecent_on_read, NULL);
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "Error: Failed to read characteristic; rc=%d\n", rc);
        goto err;
    }

    return;

err:
    ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:113-141`

### Step 6: GATT Write Operation

```c
static int blecent_on_read(uint16_t conn_handle,
                          const struct ble_gatt_error *error,
                          struct ble_gatt_attr *attr,
                          void *arg)
{
    MODLOG_DFLT(INFO, "Read complete; status=%d conn_handle=%d",
                error->status, conn_handle);

    if (error->status == 0) {
        MODLOG_DFLT(INFO, " attr_handle=%d value=", attr->handle);
        print_mbuf(attr->om);
    }

    // After read, perform a write
    const struct peer_chr *chr;
    int len = 1000;
    uint8_t value[len];
    struct os_mbuf *txom;

    const struct peer *peer = peer_find(conn_handle);
    chr = peer_chr_find_uuid(peer,
                             BLE_UUID16_DECLARE(LE_PHY_UUID16),
                             BLE_UUID16_DECLARE(LE_PHY_CHR_UUID16));
    if (chr == NULL) {
        MODLOG_DFLT(ERROR, "Error: Characteristic not found\n");
        goto err;
    }

    // Fill value array with data
    for (int i = 0; i < len; i++) {
        value[i] = i;
    }

    // Convert to mbuf
    txom = ble_hs_mbuf_from_flat(&value, len);
    if (!txom) {
        MODLOG_DFLT(ERROR, "Insufficient memory");
        goto err;
    }

    // Perform long write (for data > MTU)
    rc = ble_gattc_write_long(conn_handle, chr->chr.val_handle, 0,
                              txom, blecent_on_write, NULL);
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "Error: Failed to write; rc=%d\n", rc);
        goto err;
    }
    return 0;

err:
    return ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/main/main.c:56-111`

### GATT Discovery Process Timeline

The example output shows the complete discovery process:

```
1. Extended discovery initiated
2. Advertisement received → Connect
3. Connection established (1M/2M/Coded PHY)
4. GATT: Discover all services
5. GATT: Discover characteristics (for each service)
6. GATT: Discover descriptors (for each characteristic)
7. Service discovery complete
8. GATT read operation
9. GATT write operation
10. Disconnect
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_phy/phy_cent/README.md:58-197`

### Key Discovery Functions

```c
// Discover all services, characteristics, and descriptors
int peer_disc_all(uint16_t conn_handle,
                  peer_disc_fn *disc_cb,
                  void *disc_cb_arg);

// Discover specific service by UUID
int peer_disc_svc_by_uuid(uint16_t conn_handle,
                          const ble_uuid_t *uuid,
                          peer_disc_fn *disc_cb,
                          void *disc_cb_arg);

// Find service by UUID
const struct peer_svc *peer_svc_find_uuid(const struct peer *peer,
                                          const ble_uuid_t *uuid);

// Find characteristic by UUID
const struct peer_chr *peer_chr_find_uuid(const struct peer *peer,
                                          const ble_uuid_t *svc_uuid,
                                          const ble_uuid_t *chr_uuid);

// Find descriptor by UUID
const struct peer_dsc *peer_dsc_find_uuid(const struct peer *peer,
                                          const ble_uuid_t *svc_uuid,
                                          const ble_uuid_t *chr_uuid,
                                          const ble_uuid_t *dsc_uuid);
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/common/nimble_central_utils/esp_central.h:93-105`

---

## 8. Code Snippets and Examples {#code-snippets-and-examples}

### Complete Example: Extended Advertising Scanner with PHY Detection

```c
#include "esp_log.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"

static int scan_gap_event(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_EXT_DISC: {
        struct ble_gap_ext_disc_desc *disc = &event->ext_disc;

        // Print device address
        ESP_LOGI("SCAN", "Device: %02x:%02x:%02x:%02x:%02x:%02x",
                 disc->addr.val[5], disc->addr.val[4], disc->addr.val[3],
                 disc->addr.val[2], disc->addr.val[1], disc->addr.val[0]);

        // Print RSSI and TX power
        ESP_LOGI("SCAN", "RSSI: %d dBm, TX Power: %d dBm",
                 disc->rssi, disc->tx_power);

        // Identify device capabilities by PHY
        const char *prim_phy_str = (disc->prim_phy == 1) ? "1M" :
                                   (disc->prim_phy == 3) ? "Coded" : "Unknown";
        const char *sec_phy_str = (disc->sec_phy == 0) ? "None" :
                                  (disc->sec_phy == 1) ? "1M" :
                                  (disc->sec_phy == 2) ? "2M" :
                                  (disc->sec_phy == 3) ? "Coded" : "Unknown";

        ESP_LOGI("SCAN", "Primary PHY: %s, Secondary PHY: %s",
                 prim_phy_str, sec_phy_str);

        // Device classification
        if (disc->legacy_event_type != 0) {
            ESP_LOGI("SCAN", "Device Type: Legacy BLE 4.x");
        } else if (disc->sec_phy == 2) {
            ESP_LOGI("SCAN", "Device Type: BLE 5.0+ High Throughput (2M PHY)");
        } else if (disc->prim_phy == 3 || disc->sec_phy == 3) {
            ESP_LOGI("SCAN", "Device Type: BLE 5.0+ Long Range (Coded PHY)");
        } else {
            ESP_LOGI("SCAN", "Device Type: BLE 5.0+ Standard");
        }

        break;
    }

    case BLE_GAP_EVENT_DISC_COMPLETE:
        ESP_LOGI("SCAN", "Discovery complete");
        break;
    }

    return 0;
}

void start_extended_scan(void)
{
    uint8_t own_addr_type;
    struct ble_gap_disc_params disc_params = {0};

    ble_hs_id_infer_auto(0, &own_addr_type);

    disc_params.filter_duplicates = 1;
    disc_params.passive = 1;
    disc_params.itvl = 0;
    disc_params.window = 0;

    ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &disc_params,
                 scan_gap_event, NULL);
}
```

### Example: Connecting on Specific PHY

```c
// Connect on 1M PHY (standard)
void connect_1m_phy(ble_addr_t *addr)
{
    uint8_t own_addr_type;
    ble_hs_id_infer_auto(0, &own_addr_type);

    set_default_le_phy(BLE_HCI_LE_PHY_1M_PREF_MASK,
                       BLE_HCI_LE_PHY_1M_PREF_MASK);

    ble_gap_connect(own_addr_type, addr, 30000, NULL,
                   gap_event_handler, NULL);
}

// Connect on 2M PHY (high throughput)
void connect_2m_phy(ble_addr_t *addr)
{
    uint8_t own_addr_type;
    ble_hs_id_infer_auto(0, &own_addr_type);

    ble_gap_ext_connect(own_addr_type, addr, 30000,
                       BLE_HCI_LE_PHY_1M_PREF_MASK | BLE_HCI_LE_PHY_2M_PREF_MASK,
                       NULL, NULL, NULL,
                       gap_event_handler, NULL);
}

// Connect on Coded PHY (long range)
void connect_coded_phy(ble_addr_t *addr)
{
    uint8_t own_addr_type;
    ble_hs_id_infer_auto(0, &own_addr_type);

    ble_gap_ext_connect(own_addr_type, addr, 30000,
                       BLE_HCI_LE_PHY_CODED_PREF_MASK,
                       NULL, NULL, NULL,
                       gap_event_handler, NULL);
}
```

### Example: Parsing Extended Advertising Data

```c
// Parse advertising data for specific UUID
bool find_uuid16_in_adv_data(const uint8_t *data, uint16_t length, uint16_t uuid)
{
    int offset = 0;

    while (offset < length) {
        uint8_t ad_len = data[offset];
        if (ad_len == 0) {
            break;  // End of advertising data
        }

        uint8_t ad_type = data[offset + 1];

        // Check for 16-bit UUID list (complete or incomplete)
        if (ad_type == 0x02 || ad_type == 0x03) {
            // Parse UUID list
            for (int i = 2; i < ad_len; i += 2) {
                uint16_t found_uuid = (data[offset + i + 1] << 8) | data[offset + i];
                if (found_uuid == uuid) {
                    return true;
                }
            }
        }

        offset += ad_len + 1;
    }

    return false;
}

// Example usage in extended discovery event
case BLE_GAP_EVENT_EXT_DISC: {
    struct ble_gap_ext_disc_desc *disc = &event->ext_disc;

    // Look for Pokemon Go Plus service UUID (example)
    if (find_uuid16_in_adv_data(disc->data, disc->length_data, 0xABF2)) {
        ESP_LOGI("SCAN", "Found device with target service!");
        // Initiate connection...
    }
    break;
}
```

### Example: Periodic Advertising Synchronization

This example shows how to sync with periodic advertising (from periodic_sync example):

```c
case BLE_GAP_EVENT_EXT_DISC: {
    struct ble_gap_ext_disc_desc *disc = &event->ext_disc;

    // Check if device has periodic advertising (SID != 0xFF)
    if (disc->sid == 2 && synced == 0) {
        synced++;

        ble_addr_t addr;
        uint8_t adv_sid;
        struct ble_gap_periodic_sync_params params;

        memcpy(&addr, &disc->addr, sizeof(disc->addr));
        adv_sid = disc->sid;

        // Configure sync parameters
        params.skip = 10;                    // Skip first 10 events
        params.sync_timeout = 1000;          // Timeout in 10ms units
        params.filter_duplicates = 1;        // Filter duplicate data

        // Create periodic advertising sync
        rc = ble_gap_periodic_adv_sync_create(&addr, adv_sid, &params,
                                              periodic_sync_gap_event, NULL);
        if (rc == 0) {
            ESP_LOGI("SYNC", "Periodic sync initiated");
        }
    }
    break;
}

case BLE_GAP_EVENT_PERIODIC_SYNC:
    ESP_LOGI("SYNC", "Periodic sync established");
    ESP_LOGI("SYNC", "Sync handle: %d, SID: %d",
             event->periodic_sync.sync_handle,
             event->periodic_sync.sid);
    ESP_LOGI("SYNC", "PHY: %s",
             (event->periodic_sync.adv_phy == 1) ? "1M" :
             (event->periodic_sync.adv_phy == 2) ? "2M" : "Coded");
    break;

case BLE_GAP_EVENT_PERIODIC_REPORT:
    ESP_LOGI("SYNC", "Periodic advertisement received");
    ESP_LOGI("SYNC", "Data length: %d, RSSI: %d, TX Power: %d",
             event->periodic_report.data_length,
             event->periodic_report.rssi,
             event->periodic_report.tx_power);
    // Process periodic advertising data...
    break;

case BLE_GAP_EVENT_PERIODIC_SYNC_LOST:
    ESP_LOGI("SYNC", "Periodic sync lost");
    synced = 0;
    break;
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_periodic_sync/main/main.c:112-148`

### Example: Complete Service Discovery and GATT Operations

```c
// After connection is established
rc = peer_add(event->connect.conn_handle);
rc = peer_disc_all(event->connect.conn_handle,
                   on_disc_complete, NULL);

// Discovery complete callback
static void on_disc_complete(const struct peer *peer, int status, void *arg)
{
    if (status != 0) {
        ESP_LOGE("GATT", "Service discovery failed: %d", status);
        ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        return;
    }

    ESP_LOGI("GATT", "Service discovery complete");

    // Find and read a characteristic
    const struct peer_chr *chr;
    chr = peer_chr_find_uuid(peer,
                             BLE_UUID16_DECLARE(0x180A),  // Device Info Service
                             BLE_UUID16_DECLARE(0x2A29)); // Manufacturer Name

    if (chr != NULL) {
        ble_gattc_read(peer->conn_handle, chr->chr.val_handle,
                      on_read_complete, NULL);
    }
}

// Read complete callback
static int on_read_complete(uint16_t conn_handle,
                           const struct ble_gatt_error *error,
                           struct ble_gatt_attr *attr,
                           void *arg)
{
    if (error->status == 0) {
        ESP_LOGI("GATT", "Read successful, handle: %d", attr->handle);

        // Print the value
        struct os_mbuf *om = attr->om;
        while (om != NULL) {
            for (int i = 0; i < om->om_len; i++) {
                printf("%c", om->om_data[i]);
            }
            om = SLIST_NEXT(om, om_next);
        }
        printf("\n");
    } else {
        ESP_LOGE("GATT", "Read failed: %d", error->status);
    }

    return 0;
}
```

---

## Summary

This guide has covered the key aspects of BLE 5.0 extended advertising and PHY selection:

1. **Extended Advertising** provides more data capacity and PHY flexibility than legacy advertising
2. **Extended Discovery** uses `BLE_GAP_EVENT_EXT_DISC` events with rich metadata including PHY information
3. **PHY Selection** allows choosing between 1M (compatibility), 2M (throughput), and Coded (range)
4. **PHY Fingerprinting** enables device classification and capability detection
5. **Coded PHY** extends range up to 4x for long-range IoT applications
6. **GATT Workflow** follows a clear pattern: scan → connect → discover → read/write

### Best Practices

1. **Always support 1M PHY** for maximum compatibility
2. **Use 2M PHY** for high-throughput, short-range applications
3. **Reserve Coded PHY** for long-range scenarios where range is critical
4. **Parse extended advertising data** carefully, checking data_status field
5. **Track PHY capabilities** during discovery for device classification
6. **Use peer tracking** for organized service discovery
7. **Handle both legacy and extended** advertisements for compatibility

### Further Reading

- ESP-IDF BLE Documentation: `esp-idf/examples/bluetooth/nimble/`
- NimBLE Host API: `esp-idf/components/bt/host/nimble/nimble/`
- Bluetooth Core Specification v5.0+: Extended Advertising section

---

**Document Version**: 1.0
**Last Updated**: 2025-12-23
**Based on ESP-IDF**: v5.5.1
