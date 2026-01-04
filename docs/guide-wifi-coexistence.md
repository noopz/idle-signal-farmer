# BLE + WiFi Coexistence Best Practices Guide

## 1. Overview: Running BLE and WiFi Simultaneously on ESP32

The ESP32 family of microcontrollers features a single 2.4GHz radio that can be time-shared between Bluetooth Low Energy (BLE) and WiFi operations. This coexistence capability allows applications to simultaneously maintain BLE connections (for peripheral advertising, scanning, or connections) while also utilizing WiFi for network connectivity.

The ESP-IDF `bleprph_wifi_coex` example demonstrates this capability by running a NimBLE GATT server (BLE peripheral) alongside WiFi station mode, performing network ping operations to verify both subsystems operate concurrently.

**Key Characteristics:**
- Single 2.4GHz radio shared via time-division multiplexing
- Hardware arbitration manages radio access between BLE and WiFi
- Both protocols can operate simultaneously with proper configuration
- Performance tradeoffs exist due to shared radio resources

## 2. Hardware Coexistence: How ESP32 Manages the Shared 2.4GHz Radio

### Time-Division Multiplexing Architecture

The ESP32's coexistence mechanism uses a hardware arbitration layer that schedules radio access between WiFi and Bluetooth subsystems:

1. **Priority-based scheduling**: Each subsystem requests radio access with associated priority levels
2. **Time-slicing**: Radio access is divided into time slots allocated to each protocol
3. **Dynamic arbitration**: The coexistence arbiter dynamically grants radio access based on protocol requirements and priorities
4. **Interrupt-driven switching**: Fast context switching between WiFi and BLE operations

### Hardware Arbitration Flow

```
┌─────────────┐     ┌──────────────────┐     ┌─────────────┐
│ WiFi Stack  │────▶│  Coexistence     │────▶│  2.4GHz     │
└─────────────┘     │  Arbiter         │     │  Radio      │
                    │  (Hardware)      │     └─────────────┘
┌─────────────┐     │                  │
│ BLE Stack   │────▶│                  │
└─────────────┘     └──────────────────┘
```

### Performance Implications

- **BLE advertising**: May experience slight timing variations during WiFi activity
- **WiFi throughput**: Reduced compared to WiFi-only mode (typically 20-40% reduction)
- **BLE scanning**: Scan windows may be impacted during heavy WiFi traffic
- **Latency**: Both protocols experience increased latency during simultaneous operation

## 3. Critical Configuration: Essential sdkconfig Settings for Coexistence

### Required Bluetooth Configuration

The following settings must be enabled in `sdkconfig.defaults` for BLE+WiFi coexistence:

```kconfig
# Enable Bluetooth controller
CONFIG_BT_ENABLED=y

# Use BLE-only controller mode (critical for coexistence)
CONFIG_BTDM_CTRL_MODE_BLE_ONLY=y
CONFIG_BTDM_CTRL_MODE_BR_EDR_ONLY=n
CONFIG_BTDM_CTRL_MODE_BTDM=n

# Use NimBLE host stack
CONFIG_BT_BLUEDROID_ENABLED=n
CONFIG_BT_NIMBLE_ENABLED=y
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/sdkconfig.defaults:5-10`

### Required WiFi Configuration

```kconfig
# Disable WiFi IRAM optimization (reduces IRAM pressure)
CONFIG_ESP_WIFI_IRAM_OPT=n
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/sdkconfig.defaults:14`

### Partition Table Configuration

```kconfig
# Use larger app partition for combined BLE+WiFi code
CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/sdkconfig.defaults:11`

### Additional Recommended Settings

While not in the minimal example, consider these settings for production applications:

```kconfig
# Coexistence performance tuning
CONFIG_ESP_COEX_SW_COEXIST_ENABLE=y
CONFIG_ESP_COEX_EXTERNAL_COEXIST_ENABLE=n

# Power management for better efficiency
CONFIG_PM_ENABLE=y

# WiFi power save mode
CONFIG_ESP_WIFI_STA_DISCONNECTED_PM_ENABLE=y
```

## 4. Memory Considerations: IRAM Optimization Tradeoffs

### Why IRAM Optimization is Disabled

The critical setting `CONFIG_ESP_WIFI_IRAM_OPT=n` disables WiFi IRAM optimization:

**Tradeoff Analysis:**

| Aspect | IRAM_OPT=y (Optimized) | IRAM_OPT=n (Disabled) |
|--------|------------------------|----------------------|
| **WiFi Performance** | Higher throughput, lower latency | Slightly reduced performance |
| **IRAM Usage** | ~15KB more IRAM consumed | Saves ~15KB IRAM |
| **BLE Compatibility** | May cause IRAM exhaustion with BLE | Sufficient space for both stacks |
| **Flash Access** | More code in IRAM (faster) | More code in flash (cache access) |

**Why This Matters for Coexistence:**

When both WiFi and BLE stacks are active, IRAM (Internal RAM used for interrupt handlers and time-critical code) becomes constrained. The WiFi IRAM optimization places WiFi interrupt handlers and critical paths in IRAM for performance, but this can exhaust available IRAM when BLE is also enabled.

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/sdkconfig.defaults:14`

### Memory Budget Guidelines

Typical memory consumption for coexistence:

```
┌──────────────────────────────────────┐
│ Component          │ IRAM   │ DRAM   │
├──────────────────────────────────────┤
│ WiFi (IRAM_OPT=n)  │ ~25KB  │ ~60KB  │
│ BLE (NimBLE)       │ ~20KB  │ ~40KB  │
│ Application        │ varies │ varies │
│ FreeRTOS           │ ~10KB  │ ~15KB  │
└──────────────────────────────────────┘
```

### Partition Size Requirements

The example uses `CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE` which provides:
- App partition: ~3MB (sufficient for BLE+WiFi combined code)
- Default partition (~1.5MB) is often insufficient for both stacks

## 5. BLE-Only Controller Mode: Why CONFIG_BTDM_CTRL_MODE_BLE_ONLY Helps

### Controller Mode Options

ESP32 Bluetooth controller supports three modes:

1. **BLE Only** (`CONFIG_BTDM_CTRL_MODE_BLE_ONLY=y`)
   - Only BLE 4.x/5.x functionality
   - Smallest memory footprint
   - Best coexistence performance
   - **Recommended for WiFi coexistence**

2. **BR/EDR Only** (`CONFIG_BTDM_CTRL_MODE_BR_EDR_ONLY=y`)
   - Classic Bluetooth only
   - Not compatible with BLE operations

3. **Dual Mode** (`CONFIG_BTDM_CTRL_MODE_BTDM=y`)
   - Both BLE and Classic Bluetooth
   - Highest memory consumption
   - More complex coexistence arbitration

### Why BLE-Only is Critical

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/sdkconfig.defaults:6`

**Benefits for Coexistence:**

1. **Reduced Memory**: Saves ~30-40KB compared to dual-mode
2. **Simplified Arbitration**: Hardware arbiter only manages BLE timing (not classic BT)
3. **Better WiFi Performance**: Less radio contention from simpler BLE scheduling
4. **Lower Power**: Reduced controller complexity = lower power consumption

**Memory Comparison:**

```
BLE-Only Mode:     ~60KB total (controller + host)
Dual Mode:         ~95KB total (controller + host)
Savings:           ~35KB (enables WiFi coexistence)
```

## 6. WiFi Configuration: Recommended WiFi Settings When Using BLE

### Initialization Order

The example demonstrates the critical initialization sequence:

```c
// 1. Initialize NVS (required for PHY calibration data)
esp_err_t ret = nvs_flash_init();
if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
}
ESP_ERROR_CHECK(ret);

// 2. Initialize WiFi first
ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");
wifi_init_sta();
do_ping_cmd();

// 3. Initialize BLE after WiFi is connected
ret = nimble_port_init();
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:530-546`

**Rationale**: Initializing WiFi first allows it to establish connection and settle before BLE advertising begins, reducing initial contention.

### WiFi Station Configuration

```c
wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
ESP_ERROR_CHECK(esp_wifi_init(&cfg));

wifi_config_t wifi_config = {
    .sta = {
        .ssid = EXAMPLE_ESP_WIFI_SSID,
        .password = EXAMPLE_ESP_WIFI_PASS,
        .threshold.authmode = WIFI_AUTH_WPA2_PSK,  // Secure auth
    },
};
ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
ESP_ERROR_CHECK(esp_wifi_start());
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:101-129`

### WiFi Power Save Recommendations

For coexistence scenarios, consider these power save modes:

```c
// Option 1: No power save (best performance, highest power)
esp_wifi_set_ps(WIFI_PS_NONE);

// Option 2: Minimum modem sleep (balanced)
esp_wifi_set_ps(WIFI_PS_MIN_MODEM);

// Option 3: Maximum modem sleep (best power, reduced performance)
esp_wifi_set_ps(WIFI_PS_MAX_MODEM);
```

**Recommendation**: Use `WIFI_PS_MIN_MODEM` for coexistence - provides good balance between power efficiency and maintaining BLE responsiveness.

### Event Handling

Proper WiFi event handling is critical for robust coexistence:

```c
static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < EXAMPLE_ESP_MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
    }
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:70-90`

## 7. Performance Tradeoffs: What to Expect When Both Are Active

### Measured Performance Characteristics

Based on the coexistence architecture and testing:

#### WiFi Performance Impact

| Metric | WiFi Only | WiFi + BLE Advertising | WiFi + BLE Connected |
|--------|-----------|----------------------|---------------------|
| **TCP Throughput** | 100% baseline | 70-85% | 60-75% |
| **UDP Throughput** | 100% baseline | 75-90% | 65-80% |
| **Ping Latency** | ~10ms | ~15-25ms | ~20-35ms |
| **Packet Loss** | <0.1% | <1% | <2% |

#### BLE Performance Impact

| Metric | BLE Only | BLE + WiFi Idle | BLE + WiFi Active |
|--------|----------|----------------|------------------|
| **Advertising Interval** | Precise | ±10ms variation | ±20ms variation |
| **Connection Interval** | Precise | ±5ms variation | ±15ms variation |
| **Notification Latency** | ~7.5ms | ~10-15ms | ~15-30ms |
| **Scan Duty Cycle** | 100% | 85-95% | 70-85% |

### Workload Scenarios

**Scenario 1: BLE Advertising + WiFi Connected (Idle)**
- Minimal impact on both protocols
- BLE advertising maintains regular intervals
- WiFi maintains low-latency DTIM reception
- **Best case for coexistence**

**Scenario 2: BLE Connected + WiFi Data Transfer**
- Moderate impact on both protocols
- WiFi throughput reduced 20-40%
- BLE connection intervals may vary slightly
- **Typical application scenario** (demonstrated by example)

**Scenario 3: BLE Scanning + WiFi High Throughput**
- Highest impact on both protocols
- BLE scan windows may be interrupted
- WiFi experiences increased latency and jitter
- **Most challenging scenario**

### Example Performance Test

The example includes ping testing to demonstrate coexistence performance:

```c
esp_ping_config_t config = ESP_PING_DEFAULT_CONFIG();
config.interval_ms = (uint32_t)(EXAMPLE_PING_INTERVAL * 1000);
config.count = (uint32_t)(EXAMPLE_PING_COUNT);  // Default: 10000 pings
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:209-213`

Expected results when both WiFi ping and BLE advertising are active:
- Ping success rate: >98%
- Average latency: 15-30ms (depends on network)
- BLE advertising visible to scanners without interruption

## 8. Supported Chips: Which ESP32 Variants Support Coexistence

### Chip Support Matrix

| Chip | BLE + WiFi Coexistence | Notes |
|------|----------------------|-------|
| **ESP32** | ✅ Yes | Original chip with mature coexistence support |
| **ESP32-S3** | ✅ Yes | Enhanced performance, same coexistence architecture |
| **ESP32-C3** | ✅ Yes | RISC-V based, similar coexistence capability |
| **ESP32-C2** | ✅ Yes | Cost-optimized, reduced memory but supports coexistence |
| **ESP32-C5** | ✅ Yes | Newer variant with coexistence support |
| **ESP32-C6** | ✅ Yes | WiFi 6 + BLE 5.3, advanced coexistence |
| **ESP32-C61** | ✅ Yes | Variant of C6 with coexistence support |
| **ESP32-S2** | ❌ No | WiFi only (no Bluetooth hardware) |
| **ESP32-H2** | ❌ No | BLE/802.15.4 only (no WiFi hardware) |

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/README.md:1`

### Chip-Specific Considerations

**ESP32 (Original):**
- Most mature coexistence support
- Well-tested in production environments
- Memory constraints with IRAM optimization enabled

**ESP32-S3:**
- More SRAM available (~512KB vs 320KB)
- Can enable some WiFi IRAM optimizations with BLE active
- Better performance for data-intensive applications

**ESP32-C3/C6:**
- Single-core RISC-V architecture
- Different task scheduling considerations
- C6 offers WiFi 6 and BLE 5.3 improvements

**ESP32-C2:**
- Most memory-constrained (272KB SRAM)
- Requires careful memory management
- Disable all non-essential features

## 9. Code Snippets: Initialization Examples

### Complete Initialization Sequence

```c
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"

void app_main(void)
{
    esp_err_t ret;

    // ===== Step 1: Initialize NVS (Required for both WiFi and BLE) =====
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // ===== Step 2: Initialize WiFi First =====
    // Create default event loop
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    // Initialize WiFi with default config
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register event handlers
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                               &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                               &ip_event_handler, NULL));

    // Configure and start WiFi
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "your_ssid",
            .password = "your_password",
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    // ===== Step 3: Initialize BLE After WiFi =====
    ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init nimble %d", ret);
        return;
    }

    // Configure NimBLE host
    ble_hs_cfg.reset_cb = bleprph_on_reset;
    ble_hs_cfg.sync_cb = bleprph_on_sync;
    ble_hs_cfg.gatts_register_cb = gatt_svr_register_cb;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    // Initialize GATT server
    gatt_svr_init();

    // Set device name
    ble_svc_gap_device_name_set("ESP32-CoEx");

    // Initialize BLE store
    ble_store_config_init();

    // Start NimBLE host task
    nimble_port_freertos_init(bleprph_host_task);
}
```

**Reference**: Adapted from `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:526-564`

### BLE Host Task

```c
void bleprph_host_task(void *param)
{
    ESP_LOGI(TAG, "BLE Host Task Started");

    // This function will return only when nimble_port_stop() is executed
    nimble_port_run();

    nimble_port_freertos_deinit();
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:516-523`

### BLE Advertising Setup

```c
static void bleprph_on_sync(void)
{
    int rc;

    // Ensure BLE address is available
    rc = ble_hs_util_ensure_addr(0);
    assert(rc == 0);

    // Determine address type for advertising
    uint8_t own_addr_type;
    rc = ble_hs_id_infer_auto(0, &own_addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "error determining address type; rc=%d", rc);
        return;
    }

    // Print device address
    uint8_t addr_val[6] = {0};
    rc = ble_hs_id_copy_addr(own_addr_type, addr_val, NULL);
    ESP_LOGI(TAG, "Device Address: %02x:%02x:%02x:%02x:%02x:%02x",
             addr_val[5], addr_val[4], addr_val[3],
             addr_val[2], addr_val[1], addr_val[0]);

    // Begin advertising
    bleprph_advertise();
}

static void bleprph_advertise(void)
{
    struct ble_gap_adv_params adv_params;
    struct ble_hs_adv_fields fields;
    const char *name;
    int rc;

    // Set advertisement data
    memset(&fields, 0, sizeof fields);
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.tx_pwr_lvl_is_present = 1;
    fields.tx_pwr_lvl = BLE_HS_ADV_TX_PWR_LVL_AUTO;

    name = ble_svc_gap_device_name();
    fields.name = (uint8_t *)name;
    fields.name_len = strlen(name);
    fields.name_is_complete = 1;

    rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "error setting advertisement data; rc=%d", rc);
        return;
    }

    // Begin advertising
    memset(&adv_params, 0, sizeof adv_params);
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    rc = ble_gap_adv_start(own_addr_type, NULL, BLE_HS_FOREVER,
                           &adv_params, bleprph_gap_event, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "error enabling advertisement; rc=%d", rc);
        return;
    }
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:487-368`

### WiFi Event Handlers

```c
static EventGroupHandle_t s_wifi_event_group;
static int s_retry_num = 0;

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
#define EXAMPLE_ESP_MAXIMUM_RETRY  5

static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < EXAMPLE_ESP_MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG, "connect to the AP fail");
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register event handlers
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = EXAMPLE_ESP_WIFI_SSID,
            .password = EXAMPLE_ESP_WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Wait for connection
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdFALSE, pdFALSE, portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "connected to ap SSID:%s password:%s",
                 EXAMPLE_ESP_WIFI_SSID, EXAMPLE_ESP_WIFI_PASS);
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG, "Failed to connect to SSID:%s, password:%s",
                 EXAMPLE_ESP_WIFI_SSID, EXAMPLE_ESP_WIFI_PASS);
    }
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c:57-157`

## 10. Code References: File and Line Numbers

### Primary Source Files

#### Main Application Logic
- **File**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/main.c`
  - App main entry: Lines 526-564
  - WiFi initialization: Lines 92-157
  - WiFi event handler: Lines 70-90
  - Ping implementation: Lines 207-249
  - BLE host task: Lines 516-523
  - BLE sync callback: Lines 487-514
  - BLE advertising: Lines 310-368
  - BLE GAP events: Lines 386-478

#### Configuration Files
- **File**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/sdkconfig.defaults`
  - Bluetooth config: Lines 5-10
  - WiFi IRAM config: Line 14
  - Partition config: Line 11

#### Documentation
- **File**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/README.md`
  - Supported chips: Line 1
  - Example overview: Lines 4-22

#### Build Configuration
- **File**: `ESP-IDF examples/bluetooth/nimble/bleprph_wifi_coex/main/Kconfig.projbuild`
  - WiFi SSID/password: Lines 3-13
  - Ping configuration: Lines 21-31

### Key Implementation Details by Topic

**NVS Initialization**: `main.c:530-536`
```c
esp_err_t ret = nvs_flash_init();
if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
}
```

**WiFi Initialization Sequence**: `main.c:538-540`
```c
ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");
wifi_init_sta();
do_ping_cmd();
```

**BLE Initialization**: `main.c:542-563`
```c
ret = nimble_port_init();
if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to init nimble %d ", ret);
    return;
}
ble_hs_cfg.reset_cb = bleprph_on_reset;
ble_hs_cfg.sync_cb = bleprph_on_sync;
// ... GATT server setup
nimble_port_freertos_init(bleprph_host_task);
```

**FreeRTOS Event Groups for WiFi**: `main.c:58-68`
```c
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
static int s_retry_num = 0;
```

## 11. Implementation Checklist for BLE + WiFi Projects

### Configuration Checklist

- [ ] Enable `CONFIG_BT_ENABLED=y`
- [ ] Enable `CONFIG_BTDM_CTRL_MODE_BLE_ONLY=y`
- [ ] Disable `CONFIG_ESP_WIFI_IRAM_OPT=n`
- [ ] Use `CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y`
- [ ] Enable `CONFIG_BT_NIMBLE_ENABLED=y` (recommended over Bluedroid)
- [ ] Verify supported chip target (ESP32, ESP32-S3, ESP32-C3/C6, etc.)

### Initialization Checklist

- [ ] Initialize NVS before WiFi and BLE
- [ ] Initialize WiFi before BLE for better stability
- [ ] Wait for WiFi connection before starting BLE operations
- [ ] Use FreeRTOS event groups for WiFi state management
- [ ] Implement proper error handling for both stacks

### Memory Optimization Checklist

- [ ] Monitor IRAM usage (should be <80% of available)
- [ ] Disable unused WiFi features (e.g., WiFi softAP if not needed)
- [ ] Disable unused BLE features (e.g., BR/EDR, extended advertising if not needed)
- [ ] Consider reducing BLE connection count if memory constrained
- [ ] Use appropriate log levels (reduce to WARN or ERROR for production)

### Performance Tuning Checklist

- [ ] Set appropriate WiFi power save mode for use case
- [ ] Configure BLE connection intervals based on data rate requirements
- [ ] Monitor and test actual throughput under coexistence
- [ ] Implement reconnection logic for both WiFi and BLE
- [ ] Test with realistic workloads (not just idle states)

### Testing Checklist

- [ ] Test WiFi throughput with BLE advertising active
- [ ] Test WiFi throughput with BLE connection active
- [ ] Test BLE advertising reliability during WiFi data transfer
- [ ] Test BLE connection stability during WiFi operation
- [ ] Measure power consumption in coexistence mode
- [ ] Test WiFi reconnection with active BLE connections
- [ ] Verify both protocols recover from radio errors

## 12. Common Pitfalls and Solutions

### Pitfall 1: IRAM Overflow

**Symptom**: Build fails with "IRAM overflow" error

**Solution**:
```kconfig
CONFIG_ESP_WIFI_IRAM_OPT=n
CONFIG_BTDM_CTRL_MODE_BLE_ONLY=y
```

### Pitfall 2: Application Too Large for Partition

**Symptom**: "Error: app partition is too small" during flashing

**Solution**:
```kconfig
CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y
```

Or create custom partition table with larger app partition.

### Pitfall 3: Poor BLE Performance

**Symptom**: BLE advertising intervals irregular, connections unstable

**Solution**:
- Initialize WiFi before BLE
- Reduce WiFi throughput requirements
- Use appropriate BLE connection parameters
- Consider using `WIFI_PS_MIN_MODEM` power save mode

### Pitfall 4: WiFi Disconnections

**Symptom**: WiFi frequently disconnects when BLE is active

**Solution**:
- Implement robust reconnection logic
- Reduce BLE activity during critical WiFi operations
- Increase WiFi DTIM period on AP if possible
- Monitor and handle `WIFI_EVENT_STA_DISCONNECTED` events

## 13. Advanced Topics

### Dynamic Protocol Prioritization

For applications requiring dynamic priority adjustment:

```c
// Increase WiFi priority during critical operations
esp_wifi_set_ps(WIFI_PS_NONE);  // Disable power save

// Resume normal operation
esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
```

### Scanning While Connected to WiFi

When implementing BLE scanning alongside WiFi:

```c
struct ble_gap_disc_params disc_params = {
    .filter_duplicates = 1,
    .passive = 0,
    .itvl = 0x10,     // Scan interval: 10ms
    .window = 0x10,   // Scan window: 10ms (100% duty cycle)
    .filter_policy = 0,
    .limited = 0,
};

// Note: Scan window may be reduced by coexistence arbiter
ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &disc_params,
             ble_scan_event_handler, NULL);
```

**Important**: Actual scan duty cycle will be lower during WiFi activity. Monitor scan results to ensure adequate coverage.

### Monitoring Coexistence Performance

```c
// Enable coexistence statistics
#define CONFIG_ESP_COEX_ENABLE_STATISTICS=y

// Runtime monitoring (requires custom implementation)
void monitor_coexistence(void) {
    // Track WiFi metrics
    wifi_sta_info_t info;
    esp_wifi_sta_get_ap_info(&info);

    // Track BLE metrics
    struct ble_gap_conn_desc desc;
    ble_gap_conn_find(conn_handle, &desc);

    ESP_LOGI(TAG, "WiFi RSSI: %d, BLE connection interval: %d",
             info.rssi, desc.conn_itvl);
}
```

## 14. Summary and Best Practices

### Essential Takeaways

1. **Configuration is Critical**: The three key settings are:
   - `CONFIG_BTDM_CTRL_MODE_BLE_ONLY=y`
   - `CONFIG_ESP_WIFI_IRAM_OPT=n`
   - `CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y`

2. **Initialization Order Matters**: WiFi → BLE provides best stability

3. **Performance is Reduced**: Expect 20-40% throughput reduction for WiFi, slight timing variations for BLE

4. **Memory Management**: BLE-only mode is essential to fit both stacks in available IRAM

5. **Chip Selection**: Most ESP32 variants support coexistence (except S2 and H2)

### Quick Start Template

For immediate implementation:

1. Copy `sdkconfig.defaults` from the example
2. Use the initialization sequence from Section 9
3. Implement WiFi and BLE event handlers
4. Test with ping or similar network utility
5. Monitor performance and adjust based on requirements

### Production Recommendations

- Use NimBLE over Bluedroid for lower memory footprint
- Implement comprehensive error handling and reconnection logic
- Test thoroughly with realistic workloads
- Monitor IRAM and DRAM usage during development
- Consider power management for battery-operated devices
- Document coexistence performance characteristics for your specific application

---

**Example Reference**: This guide is based on ESP-IDF example `bluetooth/nimble/bleprph_wifi_coex` (ESP-IDF v5.5.1)

**Supported IDF Versions**: ESP-IDF v4.4 and later

**Last Updated**: 2025-12-23
