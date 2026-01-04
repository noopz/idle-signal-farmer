# BLE Device Scanning Best Practices Guide

Based on the ESP-IDF NimBLE `blecent` (BLE Central) example, this guide provides practical implementation patterns for building robust BLE device scanners.

## Table of Contents
1. [Overview](#overview)
2. [Scanning Setup](#scanning-setup)
3. [Advertisement Parsing](#advertisement-parsing)
4. [Event Handling](#event-handling)
5. [Device Filtering](#device-filtering)
6. [Memory Optimization](#memory-optimization)
7. [Best Practices](#best-practices)
8. [Code References](#code-references)

---

## Overview

The `blecent` example demonstrates a complete BLE Central implementation that:
- Performs passive/active scanning for BLE peripherals
- Parses advertisement data to identify devices
- Filters devices by MAC address, service UUIDs, and connectable flags
- Connects to interesting devices and performs GATT operations
- Manages peer device state and service discovery

**Why blecent is the foundation for BLE scanning:**
- Clean separation between scanning, connection, and GATT operations
- Production-ready advertisement parsing using NimBLE's helper functions
- Comprehensive GAP event handling with error recovery
- Memory-efficient peer tracking using memory pools
- Support for both legacy and extended advertising

---

## Scanning Setup

### Basic Scan Configuration

The core scanning function configures and initiates a BLE scan:

**File:** `main.c:441-478`

```c
static void
blecent_scan(void)
{
    uint8_t own_addr_type;
    struct ble_gap_disc_params disc_params = {0};
    int rc;

    /* Figure out address to use while advertising (no privacy for now) */
    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "error determining address type; rc=%d\n", rc);
        return;
    }

    /* Tell the controller to filter duplicates; we don't want to process
     * repeated advertisements from the same device.
     */
    disc_params.filter_duplicates = 1;

    /**
     * Perform a passive scan.  I.e., don't send follow-up scan requests to
     * each advertiser.
     */
    disc_params.passive = 1;

    /* Use defaults for the rest of the parameters. */
    disc_params.itvl = 0;      // Default: 10ms intervals
    disc_params.window = 0;    // Default: 10ms window
    disc_params.filter_policy = 0;
    disc_params.limited = 0;

    rc = ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &disc_params,
                      blecent_gap_event, NULL);
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "Error initiating GAP discovery procedure; rc=%d\n",
                    rc);
    }
}
```

### Passive vs. Active Scanning

**Passive Scan** (`disc_params.passive = 1`):
- Lower power consumption
- Does not send scan requests
- Only receives ADV_IND, ADV_NONCONN_IND, ADV_SCAN_IND packets
- Best for continuous monitoring applications

**Active Scan** (`disc_params.passive = 0`):
- Sends SCAN_REQ to get SCAN_RSP with additional data
- Higher power consumption
- Required to get complete device name or manufacturer data if split across packets
- Best for one-time device discovery

### Scan Parameters Tuning

```c
// For faster discovery (higher power consumption)
disc_params.itvl = 0x10;   // 10ms intervals
disc_params.window = 0x10; // 100% duty cycle

// For power efficiency (slower discovery)
disc_params.itvl = 0x800;  // 1.28 seconds
disc_params.window = 0x12; // 11.25ms window (~1% duty cycle)

// Balanced approach
disc_params.itvl = 0;      // Use NimBLE defaults (10ms)
disc_params.window = 0;    // Use NimBLE defaults (10ms)
```

### Starting Scan on Sync

**File:** `main.c:984-998`

```c
static void
blecent_on_sync(void)
{
    int rc;

    /* Make sure we have proper identity address set (public preferred) */
    rc = ble_hs_util_ensure_addr(0);
    assert(rc == 0);

    /* Begin scanning for a peripheral to connect to. */
    blecent_scan();
}
```

The scan is initiated when the BLE host synchronizes, registered via:

**File:** `main.c:1063-1064`

```c
ble_hs_cfg.sync_cb = blecent_on_sync;
```

---

## Advertisement Parsing

### Using NimBLE's Advertisement Parser

The recommended approach is to use `ble_hs_adv_parse_fields()` for safe, structured parsing:

**File:** `main.c:724-736` (in `blecent_gap_event()`)

```c
case BLE_GAP_EVENT_DISC:
    rc = ble_hs_adv_parse_fields(&fields, event->disc.data,
                                 event->disc.length_data);
    if (rc != 0) {
        return 0;  // Skip malformed advertisements
    }

    /* An advertisement report was received during GAP discovery. */
    print_adv_fields(&fields);

    /* Try to connect to the advertiser if it looks interesting. */
    blecent_connect_if_interesting(&event->disc);
    return 0;
```

### Advertisement Data Structure

**File:** `esp_central.h:29` and NimBLE headers

The `ble_hs_adv_fields` structure contains:

```c
struct ble_hs_adv_fields {
    uint8_t flags;                    // AD Type 0x01

    // Service UUIDs
    ble_uuid16_t *uuids16;           // 16-bit UUIDs
    uint8_t num_uuids16;
    uint8_t uuids16_is_complete;

    ble_uuid32_t *uuids32;           // 32-bit UUIDs
    uint8_t num_uuids32;
    uint8_t uuids32_is_complete;

    ble_uuid128_t *uuids128;         // 128-bit UUIDs
    uint8_t num_uuids128;
    uint8_t uuids128_is_complete;

    // Device name
    uint8_t *name;
    uint8_t name_len;
    uint8_t name_is_complete;

    // Manufacturer data
    uint8_t *mfg_data;
    uint16_t mfg_data_len;

    // Service data
    uint8_t *svc_data_uuid16;
    uint8_t svc_data_uuid16_len;

    // Other fields
    int8_t tx_pwr_lvl;
    uint8_t tx_pwr_lvl_is_present;
    uint16_t appearance;
    uint8_t appearance_is_present;
    // ... more fields
};
```

### Extracting Specific Advertisement Fields

**Device Name:**
**File:** `misc.c:154-160`

```c
if (fields->name != NULL) {
    assert(fields->name_len < sizeof s - 1);
    memcpy(s, fields->name, fields->name_len);
    s[fields->name_len] = '\0';
    MODLOG_DFLT(DEBUG, "    name(%scomplete)=%s\n",
                fields->name_is_complete ? "" : "in", s);
}
```

**Service UUIDs (16-bit):**
**File:** `misc.c:124-132`

```c
if (fields->uuids16 != NULL) {
    MODLOG_DFLT(DEBUG, "    uuids16(%scomplete)=",
                fields->uuids16_is_complete ? "" : "in");
    for (i = 0; i < fields->num_uuids16; i++) {
        print_uuid(&fields->uuids16[i].u);
        MODLOG_DFLT(DEBUG, " ");
    }
    MODLOG_DFLT(DEBUG, "\n");
}
```

**Manufacturer Data:**
**File:** `misc.c:274-278`

```c
if (fields->mfg_data != NULL) {
    MODLOG_DFLT(DEBUG, "    mfg_data=");
    print_bytes(fields->mfg_data, fields->mfg_data_len);
    MODLOG_DFLT(DEBUG, "\n");
}
```

### Manual Advertisement Parsing (Extended Advertising)

For extended advertising or manual parsing:

**File:** `main.c:531-547` (in `ext_blecent_should_connect()`)

```c
int offset = 0;
int ad_struct_len = 0;

do {
    ad_struct_len = disc->data[offset];

    if (!ad_struct_len) {
        break;
    }

    /* Search if ANS UUID is advertised */
    if (disc->data[offset] == 0x03 && disc->data[offset + 1] == 0x03) {
        if (disc->data[offset + 2] == 0x18 && disc->data[offset + 3] == 0x11) {
            return 1;  // Found Alert Notification Service
        }
    }

    offset += ad_struct_len + 1;

} while (offset < disc->length_data);
```

**Advertisement Data Format:**
```
[Length] [Type] [Data...]
   1B      1B    (Length-1)B
```

Common AD Types:
- `0x01` - Flags
- `0x02` - Incomplete List of 16-bit UUIDs
- `0x03` - Complete List of 16-bit UUIDs
- `0x06` - Incomplete List of 128-bit UUIDs
- `0x07` - Complete List of 128-bit UUIDs
- `0x08` - Shortened Local Name
- `0x09` - Complete Local Name
- `0xFF` - Manufacturer Specific Data

---

## Event Handling

### GAP Event Callback Structure

The GAP event callback is the heart of BLE scanning and connection management:

**File:** `main.c:709-976`

```c
static int
blecent_gap_event(struct ble_gap_event *event, void *arg)
{
    struct ble_gap_conn_desc desc;
    struct ble_hs_adv_fields fields;
    int rc;

    switch (event->type) {
    case BLE_GAP_EVENT_DISC:
        // Handle advertisement reception
        break;

    case BLE_GAP_EVENT_CONNECT:
        // Handle connection establishment
        break;

    case BLE_GAP_EVENT_DISCONNECT:
        // Handle disconnection
        break;

    case BLE_GAP_EVENT_DISC_COMPLETE:
        // Handle scan completion
        break;

    case BLE_GAP_EVENT_ENC_CHANGE:
        // Handle encryption state change
        break;

    case BLE_GAP_EVENT_NOTIFY_RX:
        // Handle notifications/indications
        break;

    case BLE_GAP_EVENT_MTU:
        // Handle MTU update
        break;

    default:
        return 0;
    }
}
```

### Key Events for Scanning

**1. BLE_GAP_EVENT_DISC (Advertisement Received):**

**File:** `main.c:724-736`

```c
case BLE_GAP_EVENT_DISC:
    rc = ble_hs_adv_parse_fields(&fields, event->disc.data,
                                 event->disc.length_data);
    if (rc != 0) {
        return 0;
    }

    /* An advertisement report was received during GAP discovery. */
    print_adv_fields(&fields);

    /* Try to connect to the advertiser if it looks interesting. */
    blecent_connect_if_interesting(&event->disc);
    return 0;
```

Available data in `event->disc`:
- `event->disc.addr` - Device address
- `event->disc.event_type` - ADV_IND, ADV_SCAN_IND, etc.
- `event->disc.rssi` - Signal strength
- `event->disc.data` - Raw advertisement data
- `event->disc.length_data` - Length of advertisement data

**2. BLE_GAP_EVENT_DISC_COMPLETE (Scan Timeout/Completion):**

**File:** `main.c:831-834`

```c
case BLE_GAP_EVENT_DISC_COMPLETE:
    MODLOG_DFLT(INFO, "discovery complete; reason=%d\n",
                event->disc_complete.reason);
    return 0;
```

Reasons for completion:
- Timeout (if duration was set)
- Manual stop via `ble_gap_disc_cancel()`
- Error condition

**3. BLE_GAP_EVENT_CONNECT (Connection Established):**

**File:** `main.c:738-808`

```c
case BLE_GAP_EVENT_CONNECT:
    if (event->connect.status == 0) {
        /* Connection successfully established. */
        MODLOG_DFLT(INFO, "Connection established ");

        rc = ble_gap_conn_find(event->connect.conn_handle, &desc);
        assert(rc == 0);
        print_conn_desc(&desc);

        /* Remember peer. */
        rc = peer_add(event->connect.conn_handle);
        if (rc != 0) {
            MODLOG_DFLT(ERROR, "Failed to add peer; rc=%d\n", rc);
            return 0;
        }

        /* Perform service discovery */
        rc = peer_disc_all(event->connect.conn_handle,
                    blecent_on_disc_complete, NULL);
    } else {
        /* Connection attempt failed; resume scanning. */
        MODLOG_DFLT(ERROR, "Error: Connection failed; status=%d\n",
                    event->connect.status);
        blecent_scan();
    }
    return 0;
```

**4. BLE_GAP_EVENT_DISCONNECT (Connection Terminated):**

**File:** `main.c:810-829`

```c
case BLE_GAP_EVENT_DISCONNECT:
    /* Connection terminated. */
    MODLOG_DFLT(INFO, "disconnect; reason=%d ", event->disconnect.reason);
    print_conn_desc(&event->disconnect.conn);

    /* Forget about peer. */
    peer_delete(event->disconnect.conn.conn_handle);

    /* Resume scanning. */
    blecent_scan();
    return 0;
```

### Error Handling Patterns

**Parse Errors:**
```c
rc = ble_hs_adv_parse_fields(&fields, event->disc.data,
                             event->disc.length_data);
if (rc != 0) {
    return 0;  // Silently skip malformed advertisements
}
```

**Connection Errors:**
```c
if (event->connect.status == 0) {
    // Success path
} else {
    // Failure: log error and resume scanning
    MODLOG_DFLT(ERROR, "Error: Connection failed; status=%d\n",
                event->connect.status);
    blecent_scan();
}
```

**GATT Errors:**
```c
if (error->status != 0) {
    // Terminate connection on GATT errors
    return ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
}
```

---

## Device Filtering

### By Connectable Flag

**File:** `main.c:567-571`

```c
/* The device has to be advertising connectability. */
if (disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
        disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
    return 0;  // Not connectable, skip
}
```

Event types:
- `BLE_HCI_ADV_RPT_EVTYPE_ADV_IND` - Connectable undirected advertising
- `BLE_HCI_ADV_RPT_EVTYPE_DIR_IND` - Connectable directed advertising
- `BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND` - Scannable undirected advertising
- `BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND` - Non-connectable undirected advertising

### By MAC Address

**File:** `main.c:578-603`

```c
if (strlen(CONFIG_EXAMPLE_PEER_ADDR) &&
    (strncmp(CONFIG_EXAMPLE_PEER_ADDR, "ADDR_ANY", strlen("ADDR_ANY")) != 0)) {

    ESP_LOGI(tag, "Peer address from menuconfig: %s", CONFIG_EXAMPLE_PEER_ADDR);

    /* Convert string to address */
    sscanf(CONFIG_EXAMPLE_PEER_ADDR, "%lx:%lx:%lx:%lx:%lx:%lx",
           &peer_addr[5], &peer_addr[4], &peer_addr[3],
           &peer_addr[2], &peer_addr[1], &peer_addr[0]);

    /* Conversion */
    for (int i=0; i<6; i++) {
       test_addr[i] = (uint8_t)peer_addr[i];
    }

    if (memcmp(test_addr, disc->addr.val, sizeof(disc->addr.val)) != 0) {
        return 0;  // Address doesn't match, skip
    }
}
```

**Note:** BLE addresses are stored in little-endian format (LSB first).

### By Service UUID

**File:** `main.c:605-614`

```c
/* The device has to advertise support for the Alert Notification
 * service (0x1811).
 */
for (i = 0; i < fields.num_uuids16; i++) {
    if (ble_uuid_u16(&fields.uuids16[i].u) == BLECENT_SVC_ALERT_UUID) {
        return 1;  // Found matching service
    }
}

return 0;  // No matching service
```

### By RSSI Threshold

Not implemented in blecent, but easy to add:

```c
#define MIN_RSSI -80  // dBm

case BLE_GAP_EVENT_DISC:
    if (event->disc.rssi < MIN_RSSI) {
        return 0;  // Too weak, skip
    }
    // Continue processing...
```

### Combined Filter Example

**File:** `main.c:552-615` (complete function)

```c
static int
blecent_should_connect(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    int rc;
    int i;

    memset(peer_addr, 0x0, sizeof peer_addr);

    /* The device has to be advertising connectability. */
    if (disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_ADV_IND &&
            disc->event_type != BLE_HCI_ADV_RPT_EVTYPE_DIR_IND) {
        return 0;
    }

    rc = ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data);
    if (rc != 0) {
        return 0;
    }

    if (strlen(CONFIG_EXAMPLE_PEER_ADDR) &&
        (strncmp(CONFIG_EXAMPLE_PEER_ADDR, "ADDR_ANY", strlen("ADDR_ANY")) != 0)) {

        /* MAC address filtering logic */
        // ... (see above)

        if (memcmp(test_addr, disc->addr.val, sizeof(disc->addr.val)) != 0) {
            return 0;
        }
    }

    /* The device has to advertise support for the Alert Notification service */
    for (i = 0; i < fields.num_uuids16; i++) {
        if (ble_uuid_u16(&fields.uuids16[i].u) == BLECENT_SVC_ALERT_UUID) {
            return 1;
        }
    }

    return 0;
}
```

### Filter by Device Name

```c
if (fields.name != NULL && fields.name_len > 0) {
    char name_buf[32];
    size_t name_len = fields.name_len < sizeof(name_buf) - 1
                      ? fields.name_len
                      : sizeof(name_buf) - 1;
    memcpy(name_buf, fields.name, name_len);
    name_buf[name_len] = '\0';

    if (strcmp(name_buf, "TargetDevice") == 0) {
        return 1;  // Name matches
    }
}
```

---

## Memory Optimization

### Configuration Flags for RAM Reduction

The README provides a comprehensive table of memory-saving configurations. Here are the most impactful changes:

**File:** `README.md:134-162`

#### Security & Encryption (Save ~4.1 KB)

```kconfig
# Disable Secure Connections (saves 2040 bytes)
CONFIG_BT_NIMBLE_SM_SC=n

# Disable Security Manager entirely (saves 2072 bytes)
CONFIG_BT_NIMBLE_SECURITY_ENABLE=n

# Disable LL encryption (saves 32 bytes)
CONFIG_BT_NIMBLE_LL_CFG_FEAT_LE_ENCRYPTION=n
```

**Trade-off:** No pairing, bonding, or encrypted connections. Only use for scanning-only applications.

#### Connection Management (Save ~1.1 KB)

```kconfig
# Reduce max connections from 3 to 1 (saves 480 bytes)
CONFIG_BT_NIMBLE_MAX_CONNECTIONS=1

# Reduce max bonds from 3 to 1 (saves 448 bytes)
CONFIG_BT_NIMBLE_MAX_BONDS=1

# Reduce CCCDs from 8 to 1 (saves 112 bytes)
CONFIG_BT_NIMBLE_MAX_CCCDS=1

# Disable connection reattempt (saves 256 bytes)
CONFIG_BT_NIMBLE_ENABLE_CONN_REATTEMPT=n
```

**Trade-off:** Can only maintain one connection at a time. Perfect for scanners that connect to one device at a time.

#### GATT Configuration (Save 112 bytes)

```kconfig
# Reduce GATT procedures from 4 to 2 (saves 112 bytes)
CONFIG_BT_NIMBLE_GATT_MAX_PROCS=2
```

**Trade-off:** Limits concurrent GATT operations. Rarely a problem in practice.

#### Transport Layer (Save 240 bytes)

```kconfig
# Reduce event count from 30 to 15 (saves 240 bytes)
CONFIG_BT_NIMBLE_TRANSPORT_EVT_COUNT=15
```

#### Flash Optimization (Save ~10.7 KB)

```kconfig
# Use ROM implementation (saves 9804 bytes)
CONFIG_SPI_FLASH_ROM_IMPL=y

# Disable unused flash chip support
CONFIG_SPI_FLASH_SUPPORT_ISSI_CHIP=n      # 0 bytes (keep minimal)
CONFIG_SPI_FLASH_SUPPORT_MXIC_CHIP=n      # 140 bytes
CONFIG_SPI_FLASH_SUPPORT_GD_CHIP=n        # 648 bytes
CONFIG_SPI_FLASH_SUPPORT_WINBOND_CHIP=n   # 8 bytes
CONFIG_SPI_FLASH_SUPPORT_BOYA_CHIP=n      # 140 bytes
CONFIG_SPI_FLASH_SUPPORT_TH_CHIP=n        # 136 bytes

# Disable encrypted flash (saves 704 bytes)
CONFIG_SPI_FLASH_ENABLE_ENCRYPTED_READ_WRITE=n
```

#### Compiler & System Optimization (Save ~19.3 KB)

```kconfig
# Optimize for size (saves 8408 bytes)
CONFIG_COMPILER_OPTIMIZATION_SIZE=y

# Disable assertions (saves 5896 bytes)
CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_DISABLE=y

# Disable VFS termios (saves 424 bytes)
CONFIG_VFS_SUPPORT_TERMIOS=n

# Disable VFS IO (saves 2008 bytes)
CONFIG_VFS_SUPPORT_IO=n

# Disable coexistence (saves 896 bytes)
CONFIG_ESP_COEX_SW_COEXIST_ENABLE=n

# Disable watchdog (saves 528 bytes)
CONFIG_ESP_TASK_WDT_EN=n

# Disable logging (saves 2592 bytes)
CONFIG_LOG_DEFAULT_LEVEL_NONE=y
```

**Trade-off:** Harder debugging, no logging output.

### Memory Pool Configuration for Peer Tracking

**File:** `main.c:1069-1076`

```c
/* Initialize data structures to track connected peers. */
#if MYNEWT_VAL(BLE_INCL_SVC_DISCOVERY) || MYNEWT_VAL(BLE_GATT_CACHING_INCLUDE_SERVICES)
    rc = peer_init(MYNEWT_VAL(BLE_MAX_CONNECTIONS), 64, 64, 64, 64);
    assert(rc == 0);
#else
    rc = peer_init(MYNEWT_VAL(BLE_MAX_CONNECTIONS), 64, 64, 64);
    assert(rc == 0);
#endif
```

**File:** `peer.c:1000-1095`

```c
int
peer_init(int max_peers, int max_svcs, int max_chrs, int max_dscs)
{
    // Allocates memory pools for:
    // - max_peers: Number of simultaneous connections
    // - max_svcs: Services per peer (64 is generous)
    // - max_chrs: Characteristics per peer (64 is generous)
    // - max_dscs: Descriptors per peer (64 is generous)
}
```

For scanning-only applications, reduce these:

```c
// Scanning only (no GATT operations)
rc = peer_init(1, 1, 1, 1);

// Minimal GATT operations
rc = peer_init(1, 8, 16, 8);

// Full GATT support (default)
rc = peer_init(MYNEWT_VAL(BLE_MAX_CONNECTIONS), 64, 64, 64);
```

### Total Memory Savings

Applying all optimizations:
- **Total RAM saved:** ~38.5 KB
- **Most impactful:** Compiler optimization (14.3 KB), Flash optimization (10.7 KB), Security disable (4.1 KB)
- **Minimal impact:** Security features, logging, multiple connections

---

## Best Practices

### Threading Model

NimBLE uses a dedicated host task for all BLE operations:

**File:** `main.c:1000-1007`

```c
void blecent_host_task(void *param)
{
    ESP_LOGI(tag, "BLE Host Task Started");
    /* This function will return only when nimble_port_stop() is executed */
    nimble_port_run();

    nimble_port_freertos_deinit();
}
```

**Started via:**

**File:** `main.c:1089`

```c
nimble_port_freertos_init(blecent_host_task);
```

**Key Threading Rules:**

1. **Never block in GAP callbacks** - Return quickly from `blecent_gap_event()`. Offload heavy processing to a separate task.

2. **Use thread-safe queues** - If passing data between GAP callback and application tasks:
```c
QueueHandle_t adv_queue;

case BLE_GAP_EVENT_DISC:
    // In GAP callback - don't block!
    xQueueSend(adv_queue, &event->disc, 0);
    return 0;

// In separate task
void process_advertisements(void *param) {
    struct ble_gap_disc_desc disc;
    while (1) {
        if (xQueueReceive(adv_queue, &disc, portMAX_DELAY)) {
            // Heavy processing here
        }
    }
}
```

3. **All NimBLE API calls must be from BLE task or synchronized** - Use `ble_hs_lock()` / `ble_hs_unlock()` if calling from other tasks.

### Error Handling Strategies

**1. Parse Errors - Skip Silently:**
```c
rc = ble_hs_adv_parse_fields(&fields, data, len);
if (rc != 0) {
    return 0;  // Malformed advertisement, move on
}
```

**2. Connection Errors - Resume Scanning:**

**File:** `main.c:801-806`

```c
} else {
    /* Connection attempt failed; resume scanning. */
    MODLOG_DFLT(ERROR, "Error: Connection failed; status=%d\n",
                event->connect.status);
    blecent_scan();
}
```

**3. GATT Errors - Terminate Connection:**

**File:** `main.c:404-406`

```c
err:
    /* Terminate the connection. */
    ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
```

**4. Discovery Errors - Abort and Clean Up:**

**File:** `main.c:416-422`

```c
if (status != 0) {
    /* Service discovery failed.  Terminate the connection. */
    MODLOG_DFLT(ERROR, "Error: Service discovery failed; status=%d "
                "conn_handle=%d\n", status, peer->conn_handle);
    ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
    return;
}
```

### Initialization Sequence

**File:** `main.c:1045-1100`

```c
void app_main(void)
{
    /* 1. Initialize NVS for PHY calibration data */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* 2. Initialize NimBLE port */
    ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(tag, "Failed to init nimble %d ", ret);
        return;
    }

    /* 3. Configure the host callbacks */
    ble_hs_cfg.reset_cb = blecent_on_reset;
    ble_hs_cfg.sync_cb = blecent_on_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    /* 4. Initialize peer tracking */
    rc = peer_init(MYNEWT_VAL(BLE_MAX_CONNECTIONS), 64, 64, 64);
    assert(rc == 0);

    /* 5. Set device name (optional) */
    ble_svc_gap_device_name_set("nimble-blecent");

    /* 6. Initialize persistent storage */
    ble_store_config_init();

    /* 7. Start the BLE host task */
    nimble_port_freertos_init(blecent_host_task);
}
```

**Order matters!** Always:
1. NVS before BLE
2. NimBLE init before configuration
3. Callbacks before starting host task
4. Peer init before scanning
5. Storage init before pairing/bonding

### Scan Parameter Recommendations

**Continuous Monitoring (Low Power):**
```c
disc_params.passive = 1;           // Passive scan
disc_params.itvl = 0x800;          // 1.28s interval
disc_params.window = 0x12;         // 11.25ms window
disc_params.filter_duplicates = 1; // Avoid reprocessing
```

**Fast Discovery:**
```c
disc_params.passive = 0;           // Active scan
disc_params.itvl = 0x10;           // 10ms interval
disc_params.window = 0x10;         // 10ms window
disc_params.filter_duplicates = 1;
```

**Balanced (Default):**
```c
disc_params.passive = 1;
disc_params.itvl = 0;              // Use defaults (10ms)
disc_params.window = 0;            // Use defaults (10ms)
disc_params.filter_duplicates = 1;
```

### When to Stop/Restart Scanning

**Stop before connecting (if not using concurrent scan+connect):**

**File:** `main.c:641-647`

```c
#if !(MYNEWT_VAL(BLE_HOST_ALLOW_CONNECT_WITH_SCAN))
    /* Scanning must be stopped before a connection can be initiated. */
    rc = ble_gap_disc_cancel();
    if (rc != 0) {
        MODLOG_DFLT(DEBUG, "Failed to cancel scan; rc=%d\n", rc);
        return;
    }
#endif
```

**Restart after disconnect:**

**File:** `main.c:827-828`

```c
/* Resume scanning. */
blecent_scan();
```

### Handling Duplicate Advertisements

**Hardware Filtering (Recommended):**
```c
disc_params.filter_duplicates = 1;  // Controller filters duplicates
```

**Software Filtering (if needed):**
```c
#define MAX_SEEN_DEVICES 50

struct seen_device {
    uint8_t addr[6];
    uint8_t addr_type;
    uint32_t last_seen_ms;
};

static struct seen_device seen_devices[MAX_SEEN_DEVICES];
static int num_seen = 0;

static bool is_device_seen(const ble_addr_t *addr) {
    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;

    for (int i = 0; i < num_seen; i++) {
        if (seen_devices[i].addr_type == addr->type &&
            memcmp(seen_devices[i].addr, addr->val, 6) == 0) {

            // Update timestamp
            seen_devices[i].last_seen_ms = now;
            return true;
        }
    }

    // Add new device
    if (num_seen < MAX_SEEN_DEVICES) {
        memcpy(seen_devices[num_seen].addr, addr->val, 6);
        seen_devices[num_seen].addr_type = addr->type;
        seen_devices[num_seen].last_seen_ms = now;
        num_seen++;
    }

    return false;
}
```

### Reset Handling

**File:** `main.c:978-982`

```c
static void
blecent_on_reset(int reason)
{
    MODLOG_DFLT(ERROR, "Resetting state; reason=%d\n", reason);
}
```

BLE stack resets can occur due to:
- Controller assert
- Memory corruption
- HCI transport error

**Production code should:**
1. Log the reset reason
2. Clean up application state
3. Optionally restart the device
4. Stack will automatically reinitialize and call `sync_cb` again

---

## Code References

### Key Files and Functions

#### Main Application Logic
- **File:** `ESP-IDF examples/bluetooth/nimble/blecent/main/main.c`
  - `app_main()` - Lines 1045-1102 - Application entry point
  - `blecent_scan()` - Lines 441-478 - Scan configuration and initiation
  - `blecent_gap_event()` - Lines 709-976 - Central GAP event callback
  - `blecent_should_connect()` - Lines 552-615 - Device filtering logic
  - `blecent_connect_if_interesting()` - Lines 623-674 - Connection initiation
  - `blecent_on_sync()` - Lines 984-998 - BLE stack sync callback
  - `blecent_on_reset()` - Lines 978-982 - BLE stack reset callback

#### Advertisement Parsing Utilities
- **File:** `ESP-IDF examples/bluetooth/nimble/common/nimble_central_utils/misc.c`
  - `print_adv_fields()` - Lines 113-279 - Parse and display all advertisement fields
  - `print_bytes()` - Lines 17-25 - Utility to print byte arrays
  - `addr_str()` - Lines 46-57 - Convert BLE address to string
  - `print_uuid()` - Lines 59-65 - Print UUIDs in readable format
  - `print_conn_desc()` - Lines 70-89 - Display connection parameters
  - `ext_print_adv_report()` - Lines 101-110 - Extended advertising report

#### Peer Device Management
- **File:** `ESP-IDF examples/bluetooth/nimble/common/nimble_central_utils/peer.c`
  - `peer_init()` - Lines 1000-1095 - Initialize memory pools
  - `peer_add()` - Lines 922-945 - Add connected peer
  - `peer_delete()` - Lines 895-920 - Remove peer and free memory
  - `peer_find()` - Lines 60-72 - Find peer by connection handle
  - `peer_disc_all()` - Lines 865-893 - Discover all services
  - `peer_chr_find_uuid()` - Lines 698-717 - Find characteristic by UUID
  - `peer_dsc_find_uuid()` - Lines 719-738 - Find descriptor by UUID

#### Header Definitions
- **File:** `ESP-IDF examples/bluetooth/nimble/blecent/main/blecent.h`
  - Alert Notification Service UUIDs - Lines 35-40

- **File:** `ESP-IDF examples/bluetooth/nimble/common/nimble_central_utils/esp_central.h`
  - Peer data structures - Lines 28-89
  - Function prototypes - Lines 91-117

#### Configuration and Documentation
- **File:** `ESP-IDF examples/bluetooth/nimble/blecent/README.md`
  - Memory optimization table - Lines 134-162
  - Example output - Lines 73-132
  - Configuration instructions - Lines 53-71

### NimBLE Stack Headers (Reference)

Key NimBLE headers used in blecent:

```c
#include "host/ble_hs.h"          // Core BLE host definitions
#include "host/ble_gap.h"         // GAP API
#include "host/ble_gatt.h"        // GATT client API
#include "host/util/util.h"       // Utility functions
#include "nimble/nimble_port.h"   // Port layer
#include "nimble/nimble_port_freertos.h"  // FreeRTOS integration
```

---

## Summary

The `blecent` example provides a robust foundation for BLE scanning applications with:

1. **Clean Architecture**: Separation of scanning, filtering, connection, and GATT operations
2. **Production-Ready Parsing**: Using `ble_hs_adv_parse_fields()` for safe, structured access
3. **Flexible Filtering**: Multi-criteria filtering by MAC, UUID, connectable flag, etc.
4. **Memory Efficiency**: Comprehensive optimization options saving up to 38+ KB
5. **Error Recovery**: Graceful handling of parse errors, connection failures, and stack resets
6. **Thread Safety**: Proper FreeRTOS integration with dedicated BLE host task

**Quick Start Checklist:**
- [ ] Initialize NVS before BLE stack
- [ ] Configure `sync_cb` and `reset_cb` callbacks
- [ ] Set up peer tracking with `peer_init()`
- [ ] Implement `blecent_gap_event()` for `BLE_GAP_EVENT_DISC`
- [ ] Use `ble_hs_adv_parse_fields()` for advertisement parsing
- [ ] Apply memory optimizations for your use case
- [ ] Filter duplicates with `disc_params.filter_duplicates = 1`
- [ ] Resume scanning after disconnect events
- [ ] Keep GAP callbacks non-blocking

**Next Steps:**
- Review memory optimization table and apply relevant configs
- Implement custom filtering logic in `blecent_should_connect()`
- Add application-specific advertisement processing
- Test with real BLE devices and measure power consumption
- Implement production error handling and logging
