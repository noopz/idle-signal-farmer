# BLE Stack Improvement Plan

Based on analysis of the current implementation against ESP-IDF NimBLE best practices.

---

## Executive Summary

The current BLE stack has several critical issues:

1. **PASSIVE SCANNING** - No scan responses = no device names! (ROOT CAUSE)
2. **No beacon filtering** - All beacons processed (use event_type, not vendor IDs)
3. **Missing event_type** - Can't distinguish connectable devices from beacons
4. **Weak fingerprinting** - Using unstable features (OUI from random MACs)
5. **No RSSI filtering** - Distant devices clutter the list
6. **Small dedup cache** - 64 entries overflows in busy environments

---

## Priority 1: Fix Name Extraction - Switch to Active Scanning (CRITICAL)

**Problem**: Device names not appearing because passive scanning doesn't request scan responses.

**Current Code** (`ble_scanner.c:141-145`):
```c
ext_params.passive = 1;    // ← NO SCAN REQUESTS
disc_params.passive = 1;   // ← NO SCAN RESPONSES RECEIVED
```

**Why This Matters**: Most BLE devices split their advertisement:
- **ADV_IND packet**: Flags, Service UUIDs, TX Power (31 bytes max)
- **SCAN_RSP packet**: Device Name, Manufacturer Data, more UUIDs

With passive scanning, you **only see ADV_IND**. Names in SCAN_RSP are never received.

### Files to Modify:
- `components/ble_scanner/ble_scanner.c`
- `components/ble_scanner/include/ble_scanner.h`

### Step 1: Switch to Active Scanning

```c
esp_err_t ble_scanner_start(void)
{
    struct ble_gap_ext_disc_params ext_params = {0};
    struct ble_gap_disc_params disc_params = {0};

    // CHANGE: Active scanning to get scan responses (device names!)
    ext_params.passive = 0;           // Active scanning
    ext_params.itvl = 160;            // 100ms interval
    ext_params.window = 80;           // 50ms window

    disc_params.passive = 0;          // Active scanning
    disc_params.itvl = 160;
    disc_params.window = 80;
    disc_params.filter_duplicates = 0;
    // ...
}
```

### Step 2: Handle Scan Responses

Scan responses come as separate events that must be merged with the original ADV:

```c
// Pending scan state - waiting for scan response
typedef struct {
    uint8_t addr[6];
    uint8_t addr_type;
    uint8_t event_type;
    int8_t rssi;
    uint8_t adv_data[31];
    uint8_t adv_data_len;
    int64_t timestamp_us;
    bool pending;
} pending_scan_t;

#define MAX_PENDING_SCANS 16
static pending_scan_t s_pending[MAX_PENDING_SCANS];

static pending_scan_t* find_pending(const uint8_t *addr)
{
    for (int i = 0; i < MAX_PENDING_SCANS; i++) {
        if (s_pending[i].pending && memcmp(s_pending[i].addr, addr, 6) == 0) {
            return &s_pending[i];
        }
    }
    return NULL;
}

static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
        case BLE_GAP_EVENT_DISC: {
            uint8_t evt_type = event->disc.event_type;

            // SCAN_RSP - merge with pending ADV
            if (evt_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP) {
                pending_scan_t *p = find_pending(event->disc.addr.val);
                if (p) {
                    // Build complete result with both ADV + SCAN_RSP
                    ble_scan_result_t result = {0};
                    memcpy(result.addr, p->addr, 6);
                    result.addr_type = p->addr_type;
                    result.event_type = p->event_type;
                    result.rssi = event->disc.rssi;  // Use latest RSSI
                    result.timestamp_us = esp_timer_get_time();

                    // Copy ADV data
                    memcpy(result.adv_data, p->adv_data, p->adv_data_len);
                    result.adv_data_len = p->adv_data_len;

                    // Copy SCAN_RSP data
                    memcpy(result.scan_rsp_data, event->disc.data, event->disc.length_data);
                    result.scan_rsp_len = event->disc.length_data;

                    p->pending = false;  // Clear pending

                    // Now fingerprint has BOTH adv_data AND scan_rsp_data!
                    fingerprint_process_scan(&result);
                }
                break;
            }

            // Regular ADV - check if connectable (will get scan response)
            if (evt_type == BLE_HCI_ADV_RPT_EVTYPE_ADV_IND ||
                evt_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND) {
                // Store as pending, wait for scan response
                pending_scan_t *p = find_or_alloc_pending();
                if (p) {
                    memcpy(p->addr, event->disc.addr.val, 6);
                    p->addr_type = event->disc.addr.type;
                    p->event_type = evt_type;
                    p->rssi = event->disc.rssi;
                    memcpy(p->adv_data, event->disc.data, event->disc.length_data);
                    p->adv_data_len = event->disc.length_data;
                    p->timestamp_us = esp_timer_get_time();
                    p->pending = true;
                }
                break;
            }

            // Non-connectable (beacon) - process immediately, no scan response coming
            if (evt_type == BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND) {
                // FILTER: Skip beacons entirely!
                s_stats.filtered_beacons++;
                break;
            }

            break;
        }
        // ...
    }
    return 0;
}
```

### Step 3: Update Fingerprint to Use scan_rsp_data

The fingerprint code already parses `scan_rsp_data` (`fingerprint.c:259-261`):
```c
if (scan->scan_rsp_len > 0) {
    parse_adv_data(scan->scan_rsp_data, scan->scan_rsp_len, &features);
}
```

This will work once `scan_rsp_data` is actually populated!

### Expected Impact:
- **Device names will appear!** (was the main complaint)
- More accurate fingerprinting with complete advertisement data
- Slight increase in power usage (sending scan requests)

### Power Tradeoff:
- Passive: ~10mA during scan
- Active: ~12-15mA during scan (scan requests cost power)
- For a Pokemon collector game, this is acceptable

---

## Priority 2: Filter Beacons - Connectable Devices Only (MVP)

**Goal**: For the first pass, focus only on connectable devices. Filter out all beacons.

**Future**: Revisit beacon classification later (two-tier rarity system documented in Appendix A).

### Simple Beacon Filter

```c
static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
        case BLE_GAP_EVENT_DISC: {
            // MVP: Only process connectable advertisements
            uint8_t evt_type = event->disc.event_type;

            if (evt_type == BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND) {
                // Non-connectable = beacon, skip for now
                s_stats.filtered_beacons++;
                break;
            }

            // Process connectable devices (ADV_IND, DIR_IND, SCAN_IND)
            // ... rest of processing
        }
    }
}
```

### What You'll See vs. Filter

| Device State | event_type | Action |
|--------------|------------|--------|
| AirPods pairing mode | ADV_IND | ✅ Process |
| Magic Mouse discoverable | ADV_IND | ✅ Process |
| Fitbit syncing | ADV_IND | ✅ Process |
| Smart watch pairing | ADV_IND | ✅ Process |
| iPhone (normal use) | NONCONN_IND | ❌ Filtered |
| FindMy beacon | NONCONN_IND | ❌ Filtered |
| iBeacon | NONCONN_IND | ❌ Filtered |

### Expected Results

In a typical environment with beacon filtering:
- **70-90% of advertisements filtered** (beacons)
- **Remaining 10-30%** are actual connectable devices
- Device names will appear (from scan responses)
- Stable fingerprints (connectable devices have stable payloads)

### Future Enhancements

**Phase 2: Two-Tier Rarity System**
- Common creatures from beacons (iPhone Echo, FindMy Pulse)
- Rare/Legendary creatures from connectable devices
- See Appendix A for full design

**Phase 3: Security Research - Beacon Reconnaissance**
- Use beacon detection to identify nearby devices (even when not connectable)
- Research potential techniques to trigger connection states
- Explore BLE security boundaries on ESP32-S3
- This is security research territory - document findings separately

---

## Priority 3: Add event_type to ble_scan_result_t (REQUIRED FOR ABOVE)

**Note**: This is required for Priority 1 and 2 to work.

### Changes to ble_scanner.h:

```c
typedef struct {
    uint8_t addr[6];
    uint8_t addr_type;
    uint8_t event_type;           // NEW: Advertisement type
    int8_t rssi;
    uint8_t adv_data[255];
    uint8_t adv_data_len;
    uint8_t scan_rsp_data[255];
    uint8_t scan_rsp_len;
    int64_t timestamp_us;
} ble_scan_result_t;

// Event type constants (from BLE spec)
#define BLE_ADV_TYPE_CONN_IND      0x00  // Connectable undirected
#define BLE_ADV_TYPE_CONN_DIR      0x01  // Connectable directed
#define BLE_ADV_TYPE_SCAN_IND      0x02  // Scannable undirected
#define BLE_ADV_TYPE_NONCONN_IND   0x03  // Non-connectable (beacons)
#define BLE_ADV_TYPE_SCAN_RSP      0x04  // Scan response
```

### Use in Fingerprinting (optional confidence boost):

```c
// In fingerprint.c - boost confidence for connectable devices
if (scan->event_type == BLE_ADV_TYPE_CONN_IND) {
    confidence += 15;  // Connectable = likely real device
}
```

---

## Priority 4: Improve Fingerprint Stability (MEDIUM IMPACT)

**Problem**: Hash includes OUI which changes with random MACs, causing duplicate creatures.

**Current**: `fingerprint.c:317-319` - OUI always included in hash.

### Solution: Conditional OUI Usage

```c
void fingerprint_compute_hash(const fingerprint_features_t *features, uint8_t hash_out[8])
{
    uint8_t buffer[256];
    size_t pos = 0;

    // Only include OUI if address is public (stable)
    if (!features->is_random_addr) {
        memcpy(&buffer[pos], features->oui, 3);
        pos += 3;
    }

    // Include manufacturer ID and data (most stable identifier)
    buffer[pos++] = features->manufacturer_id & 0xFF;
    buffer[pos++] = (features->manufacturer_id >> 8) & 0xFF;

    // For Apple devices, skip rotating payload bytes
    if (features->manufacturer_id == 0x004C) {
        // Only include first 2 bytes of Apple data (type + length)
        uint8_t apple_stable_len = (features->manufacturer_data_len >= 2) ? 2 : features->manufacturer_data_len;
        memcpy(&buffer[pos], features->manufacturer_data, apple_stable_len);
        pos += apple_stable_len;
    } else {
        memcpy(&buffer[pos], features->manufacturer_data, features->manufacturer_data_len);
        pos += features->manufacturer_data_len;
    }

    // Rest of hash computation...
}
```

---

## Priority 5: RSSI-Based Filtering (LOW-MEDIUM IMPACT)

**Problem**: Distant devices (RSSI < -90dBm) clutter list, usually beacons or passing devices.

### Add to ble_scanner.h:

```c
typedef struct {
    int8_t min_rssi;        // Minimum RSSI to process (-100 to 0)
    bool filter_beacons;    // Filter Apple/known beacons
    bool connectable_only;  // Only process connectable advertisements
} ble_scan_filter_t;

void ble_scanner_set_filter(const ble_scan_filter_t *filter);
```

### Implementation in ble_scanner.c:

```c
static ble_scan_filter_t s_filter = {
    .min_rssi = -85,         // Default: filter very weak signals
    .filter_beacons = true,  // Default: filter beacons
    .connectable_only = false
};

static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
        case BLE_GAP_EVENT_DISC: {
            // RSSI filter
            if (event->disc.rssi < s_filter.min_rssi) {
                s_stats.filtered_weak++;
                break;
            }

            // Connectable filter
            if (s_filter.connectable_only &&
                event->disc.event_type != 0x00 &&
                event->disc.event_type != 0x01) {
                break;
            }

            // Beacon filter
            if (s_filter.filter_beacons &&
                is_apple_beacon(event->disc.data, event->disc.length_data)) {
                s_stats.filtered_beacons++;
                break;
            }

            // Process device...
        }
    }
}
```

---

## Priority 6: Increase Dedup Cache (LOW IMPACT)

**Current**: 64 entries (`fingerprint.c:23`)

**Problem**: In busy areas (malls, airports), 64 entries overflow in seconds.

### Solution:

```c
#define RECENT_CACHE_SIZE 256  // Increased from 64
```

Or use a more sophisticated structure:

```c
#define RECENT_CACHE_SIZE 128
#define CACHE_TTL_MS 30000  // 30 second TTL

typedef struct {
    uint8_t hash[8];
    int64_t timestamp;
} cache_entry_t;

static cache_entry_t s_recent_cache[RECENT_CACHE_SIZE];

static bool is_recently_seen(const uint8_t hash[8])
{
    int64_t now = esp_timer_get_time() / 1000;  // ms

    for (int i = 0; i < RECENT_CACHE_SIZE; i++) {
        if (memcmp(s_recent_cache[i].hash, hash, 8) == 0) {
            if (now - s_recent_cache[i].timestamp < CACHE_TTL_MS) {
                return true;
            }
            // Entry expired, clear it
            memset(&s_recent_cache[i], 0, sizeof(cache_entry_t));
        }
    }
    return false;
}
```

---

## Priority 7: Extended Advertising Support (FUTURE)

**Current**: `ble_scanner.c:55-78` - Handles BLE_GAP_EVENT_EXT_DISC but doesn't extract PHY info.

### Enhancement for BLE 5.0 Devices:

```c
case BLE_GAP_EVENT_EXT_DISC: {
    result.primary_phy = event->ext_disc.prim_phy;   // 1M, 2M, Coded
    result.secondary_phy = event->ext_disc.sec_phy;
    result.sid = event->ext_disc.sid;                 // Advertising set ID
    result.tx_power = event->ext_disc.tx_power;      // Actual TX power
    // ...
}
```

This helps identify newer devices that support BLE 5.0.

---

## Implementation Order

| Phase | Task | Impact | Effort | Files |
|-------|------|--------|--------|-------|
| 1 | **Add event_type to result struct** | **REQUIRED** | LOW | ble_scanner.h |
| 2 | **Active scanning + scan response merging** | **CRITICAL** | MEDIUM | ble_scanner.c |
| 3 | **Add rarity enum + determine_rarity()** | **HIGH** | LOW | fingerprint.h/c |
| 4 | **Beacon type classification** | **HIGH** | MEDIUM | fingerprint.c |
| 5 | **Apple device hint extraction** | MEDIUM | LOW | fingerprint.c |
| 6 | Rarity-based dedup windows | MEDIUM | LOW | fingerprint.c |
| 7 | Fix hash for random OUI | LOW | LOW | fingerprint.c |
| 8 | Thread safety (mutex) | LOW | LOW | ble_scanner.c |

**Note**: Phases 1-4 are the core of the two-tier system and should be implemented together.

---

## Testing Plan

### Before/After Metrics:
1. **Device names visible**: Legendary creatures should have names from scan response
2. **Rarity distribution**: Expect ~70% Common, ~20% Uncommon/Rare, ~10% Legendary
3. **Beacon classification**: iPhone Echo, FindMy Pulse, etc. should be identified
4. **No duplicates**: Same beacon type shouldn't create multiple creatures within dedup window

### Test Scenarios:
1. **Office environment**: Verify mix of Legendary (named devices) and Common (echoes)
2. **Public space**: High beacon density - verify Common creatures are classified correctly
3. **Pairing mode test**: Put AirPods in pairing mode → should be Legendary with name
4. **Rarity validation**: Same iPhone should create one "iPhone Echo" not multiple

---

---

## Expert Review Fixes (Critical)

Based on BLE and architecture expert review, these issues MUST be addressed:

### Fix 1: Correct Buffer Sizes

```c
// WRONG - plan had 31 bytes
typedef struct {
    uint8_t adv_data[31];  // ← TOO SMALL for BLE 5.0!
} pending_scan_t;

// CORRECT - BLE 5.0 extended advertising is up to 255 bytes
typedef struct {
    uint8_t addr[6];
    uint8_t addr_type;
    uint8_t event_type;
    int8_t rssi;
    uint8_t adv_data[255];    // ← MUST match ble_scan_result_t
    uint8_t adv_data_len;
    int64_t timestamp_us;
    bool pending;
} pending_scan_t;

#define MAX_PENDING_SCANS 32  // Increased from 16 for dense environments
```

### Fix 2: Implement Missing Functions with Timeout

```c
#define PENDING_TIMEOUT_US 500000  // 500ms - if no SCAN_RSP by then, process anyway

static pending_scan_t* find_or_alloc_pending(const uint8_t *addr)
{
    int64_t now = esp_timer_get_time();
    pending_scan_t *oldest = NULL;
    int64_t oldest_time = INT64_MAX;

    for (int i = 0; i < MAX_PENDING_SCANS; i++) {
        // Check for timeout first - prevents memory leaks
        if (s_pending[i].pending &&
            (now - s_pending[i].timestamp_us) > PENDING_TIMEOUT_US) {
            // Timed out waiting for SCAN_RSP - process ADV-only
            process_pending_timeout(&s_pending[i]);
            s_pending[i].pending = false;
            s_stats.pending_timeouts++;
        }

        if (!s_pending[i].pending) {
            return &s_pending[i];  // Free slot
        }

        // Track oldest for LRU eviction
        if (s_pending[i].timestamp_us < oldest_time) {
            oldest_time = s_pending[i].timestamp_us;
            oldest = &s_pending[i];
        }
    }

    // All slots full - evict oldest (LRU)
    if (oldest) {
        ESP_LOGW(TAG, "Pending buffer full, evicting oldest");
        s_stats.pending_evictions++;
        oldest->pending = false;
        return oldest;
    }

    return NULL;
}

// Process timed-out entries (got ADV but never got SCAN_RSP)
static void process_pending_timeout(pending_scan_t *p)
{
    ble_scan_result_t result = {0};
    memcpy(result.addr, p->addr, 6);
    result.addr_type = p->addr_type;
    result.event_type = p->event_type;
    result.rssi = p->rssi;
    memcpy(result.adv_data, p->adv_data, p->adv_data_len);
    result.adv_data_len = p->adv_data_len;
    result.scan_rsp_len = 0;  // No scan response received
    result.timestamp_us = p->timestamp_us;

    fingerprint_process_scan(&result);
}
```

### Fix 3: Thread Safety with Mutex

```c
#include "freertos/semphr.h"

static SemaphoreHandle_t s_pending_mutex = NULL;

esp_err_t ble_scanner_init(void)
{
    s_pending_mutex = xSemaphoreCreateMutex();
    if (!s_pending_mutex) {
        ESP_LOGE(TAG, "Failed to create pending mutex");
        return ESP_ERR_NO_MEM;
    }
    // ... rest of init
}

static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
        case BLE_GAP_EVENT_DISC: {
            // Take mutex before accessing s_pending
            if (xSemaphoreTake(s_pending_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
                ESP_LOGW(TAG, "Failed to acquire mutex, dropping advertisement");
                s_stats.mutex_failures++;
                return 0;
            }

            // ... all pending buffer access ...

            xSemaphoreGive(s_pending_mutex);
            break;
        }
    }
    return 0;
}
```

### Fix 4: Handle Out-of-Order SCAN_RSP

SCAN_RSP may arrive before ADV_IND due to NimBLE buffering:

```c
// Buffer for orphaned scan responses (arrived before their ADV_IND)
typedef struct {
    uint8_t addr[6];
    uint8_t data[255];
    uint8_t len;
    int64_t timestamp_us;
    bool valid;
} orphaned_scan_rsp_t;

#define MAX_ORPHANED 8
static orphaned_scan_rsp_t s_orphaned[MAX_ORPHANED];

// In SCAN_RSP handler:
if (evt_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP) {
    pending_scan_t *p = find_pending(event->disc.addr.val);
    if (p) {
        // Normal case: merge and process
        // ...
    } else {
        // Orphaned SCAN_RSP - buffer it briefly
        orphaned_scan_rsp_t *o = find_or_alloc_orphaned();
        if (o) {
            memcpy(o->addr, event->disc.addr.val, 6);
            memcpy(o->data, event->disc.data, event->disc.length_data);
            o->len = event->disc.length_data;
            o->timestamp_us = esp_timer_get_time();
            o->valid = true;
        }
    }
    break;
}

// In ADV_IND handler, check for waiting orphaned SCAN_RSP:
orphaned_scan_rsp_t *orphan = find_orphaned_by_addr(event->disc.addr.val);
if (orphan && orphan->valid) {
    // Immediately merge ADV + orphaned SCAN_RSP
    ble_scan_result_t result = {0};
    // ... populate from event->disc (ADV) + orphan (SCAN_RSP) ...
    orphan->valid = false;
    fingerprint_process_scan(&result);
} else {
    // Normal case: store as pending, wait for SCAN_RSP
    // ...
}
```

### Fix 5: Cache TTL Units (Microseconds, Not Milliseconds)

```c
// WRONG - mixing units
#define CACHE_TTL_MS 30000
if (now - s_recent_cache[i].timestamp < CACHE_TTL_MS)  // now is microseconds!

// CORRECT
#define CACHE_TTL_US 30000000  // 30 seconds in MICROSECONDS

static bool is_recently_seen(const uint8_t hash[8])
{
    int64_t now = esp_timer_get_time();  // Returns microseconds

    for (int i = 0; i < RECENT_CACHE_SIZE; i++) {
        if (memcmp(s_recent_cache[i].hash, hash, 8) == 0) {
            if (now - s_recent_cache[i].timestamp < CACHE_TTL_US) {
                return true;
            }
            // Expired - reuse this slot for new entry
            s_recent_cache[i].timestamp = now;
            return false;
        }
    }
    return false;
}
```

### Fix 6: Apple Fingerprint Hash - Exclude Payload Entirely

Apple's manufacturer data payload changes frequently (different services broadcast different data). Only the manufacturer ID (0x004C) is stable.

```c
void fingerprint_compute_hash(const fingerprint_features_t *features, uint8_t hash_out[8])
{
    uint8_t buffer[256];
    size_t pos = 0;

    // Only include OUI for PUBLIC addresses (random addresses rotate)
    if (!features->is_random_addr) {
        memcpy(&buffer[pos], features->oui, 3);
        pos += 3;
    }

    // Manufacturer ID is always stable
    buffer[pos++] = features->manufacturer_id & 0xFF;
    buffer[pos++] = (features->manufacturer_id >> 8) & 0xFF;

    // Apple devices: EXCLUDE manufacturer_data payload (it rotates)
    // Other vendors: include payload
    if (features->manufacturer_id != 0x004C) {
        memcpy(&buffer[pos], features->manufacturer_data, features->manufacturer_data_len);
        pos += features->manufacturer_data_len;
    }
    // For Apple (0x004C): we only hash the ID, not the payload

    // Service UUIDs are stable - always include
    for (int i = 0; i < features->service_uuids_16_count; i++) {
        buffer[pos++] = features->service_uuids_16[i] & 0xFF;
        buffer[pos++] = (features->service_uuids_16[i] >> 8) & 0xFF;
    }

    // ... rest of hash computation
}
```

### Fix 7: Verify NimBLE Event Type Constants

Check your NimBLE version and use the correct constants:

```c
// These are the correct defines from NimBLE's ble_gap.h
// Verify against: components/bt/host/nimble/nimble/nimble/host/include/host/ble_gap.h

#define BLE_HCI_ADV_RPT_EVTYPE_ADV_IND          0  // Connectable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_DIR_IND          1  // Connectable directed
#define BLE_HCI_ADV_RPT_EVTYPE_SCAN_IND         2  // Scannable undirected
#define BLE_HCI_ADV_RPT_EVTYPE_NONCONN_IND      3  // Non-connectable
#define BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP         4  // Scan response

// Use NimBLE's defines directly - don't redefine!
```

### Fix 8: Add Statistics for Debugging

```c
typedef struct {
    uint32_t total_advertisements;
    uint32_t unique_devices;
    uint32_t scan_duration_sec;
    uint32_t filtered_beacons;       // NEW
    uint32_t pending_timeouts;       // NEW - SCAN_RSP never arrived
    uint32_t pending_evictions;      // NEW - buffer overflow
    uint32_t orphaned_scan_responses; // NEW - SCAN_RSP before ADV
    uint32_t mutex_failures;         // NEW - couldn't acquire lock
} ble_scan_stats_t;
```

---

## Summary

The main improvements needed are:

1. **Switch to active scanning** - Fixes name extraction for connectable devices
2. **Two-tier rarity system** - Classify by event_type, not filter
   - **Legendary/Rare**: Connectable devices (ADV_IND) with names
   - **Common**: Beacon signals (NONCONN_IND) - "echoes" of devices
3. **Beacon type classification** - Identify beacon types (FindMy, Handoff, iBeacon, etc.)
4. **Apple device hints** - Extract device type from Nearby Info beacons
5. **Merge scan responses** - Combine ADV + SCAN_RSP for complete data
6. **Rarity-based dedup windows** - Aggressive for common, lenient for legendary

**Key insight**: Don't filter beacons, classify them! Most devices in the wild broadcast beacons, not connectable advertisements. By treating beacon signals as "common creatures," players can still collect in beacon-heavy environments while rare connectable devices become truly valuable finds.
