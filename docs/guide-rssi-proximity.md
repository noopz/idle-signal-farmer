# BLE RSSI Monitoring and Proximity Detection - Best Practices Guide

## Overview

This guide provides comprehensive best practices for implementing RSSI (Received Signal Strength Indicator) monitoring and proximity detection in BLE applications, based on the ESP-IDF proximity sensor example. The example demonstrates a complete proximity detection system that:

- Continuously monitors RSSI values from connected BLE devices
- Calculates path loss using TX power and RSSI measurements
- Implements threshold-based proximity alerts (high/low thresholds)
- Detects link loss and handles reconnection
- Uses standard Bluetooth SIG proximity services (Link Loss, Immediate Alert, TX Power)

This is ideal for implementing features like "nearby device" detection, proximity alerts, and distance-based triggers.

**Reference Example:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/`

## 1. RSSI Basics

### What is RSSI?

RSSI (Received Signal Strength Indicator) measures the power level of a received radio signal. In BLE:

- **Units:** dBm (decibels relative to 1 milliwatt)
- **Range:** Typically -100 dBm (very weak) to -30 dBm (very strong)
- **Sign:** Always negative; values closer to 0 indicate stronger signals
- **Scale:** Logarithmic, not linear

### RSSI and Distance Relationship

RSSI decreases logarithmically with distance:
- **Close range (< 1m):** -30 to -50 dBm
- **Medium range (1-5m):** -50 to -70 dBm
- **Long range (5-10m):** -70 to -90 dBm
- **Very long/weak (> 10m):** -90 to -100 dBm or worse

### RSSI Limitations

RSSI-based distance estimation has several challenges:

1. **Environmental Interference:** Walls, furniture, and obstacles absorb/reflect signals
2. **Multipath Effects:** Signals bounce off surfaces, causing interference
3. **Device Variance:** Different antennas and chipsets report different RSSI values
4. **Orientation Sensitivity:** Device orientation affects signal strength
5. **Human Body Absorption:** Human bodies absorb 2.4 GHz signals significantly
6. **Noise and Variability:** RSSI values fluctuate constantly, requiring filtering

**Best Practice:** Use RSSI for proximity zones (near/medium/far) rather than precise distance measurements.

## 2. Path Loss Calculation

### The Formula

Path loss is the difference between transmitted power and received power:

```c
path_loss = tx_power_level - rssi
```

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:615`

```c
path_loss = tx_pwr_lvl - rssi;
MODLOG_DFLT(INFO, "path loss = %d pwr lvl = %d rssi = %d",
            path_loss, tx_pwr_lvl, rssi);
```

### Why Path Loss?

Path loss provides a normalized metric that:
- Accounts for different device transmission powers
- Better correlates with actual distance than raw RSSI
- Can be compared across different device types
- Improves reliability of proximity detection

### Example Calculation

```
TX Power: -128 dBm (from peripheral's TX Power service)
RSSI: -75 dBm (measured at central)
Path Loss: -128 - (-75) = -53 dB

Lower path loss = device is closer
Higher path loss = device is farther
```

Note: In the example code, the default TX power value appears unusually low at -128 dBm. Typical TX power values range from -20 dBm to +4 dBm. The example may use -128 as a baseline or default value per Bluetooth specification.

## 3. TX Power Level

### Reading TX Power from GATT

TX Power Level is a standard Bluetooth characteristic (UUID: 0x2A07) in the TX Power Service (UUID: 0x1804).

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:68-88`

```c
/* Read Tx Power level characteristic. */
const struct peer_chr *chr;
int rc;
const struct peer *peer = peer_find(conn_handle);

chr = peer_chr_find_uuid(peer,
                         BLE_UUID16_DECLARE(BLE_SVC_TX_POWER_UUID16),
                         BLE_UUID16_DECLARE(BLE_SVC_PROX_CHR_UUID16_TX_PWR_LVL));
if (chr == NULL) {
    MODLOG_DFLT(ERROR, "Error: Peer doesn't support the"
                "Tx power level characteristic\n");
    goto err;
}

rc = ble_gattc_read(conn_handle, chr->chr.val_handle,
                    ble_prox_cent_on_read, NULL);
```

### TX Power Read Callback

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:36-53`

```c
static int
ble_prox_cent_on_read(uint16_t conn_handle,
                      const struct ble_gatt_error *error,
                      struct ble_gatt_attr *attr,
                      void *arg)
{
    MODLOG_DFLT(INFO, "Read on tx power level char completed; status=%d "
                "conn_handle=%d\n",
                error->status, conn_handle);
    if (error->status == 0) {
        MODLOG_DFLT(INFO, " attr_handle=%d value=", attr->handle);
        print_mbuf(attr->om);
        os_mbuf_copydata(attr->om, 0, attr->om->om_len, &tx_pwr_lvl);
        conn_peer[conn_handle].calc_path_loss = true;  // Enable path loss calculation
    }

    return 0;
}
```

### TX Power from Advertisements (Alternative)

Some devices include TX power in advertisement packets:

```c
rc = ble_hs_adv_parse_fields(&fields, event->disc.data, event->disc.length_data);
if (rc == 0 && fields.tx_pwr_lvl_is_present) {
    int8_t tx_power = fields.tx_pwr_lvl;
    // Use this for initial path loss estimation
}
```

### Best Practice: Service Discovery Workflow

1. Connect to device
2. Perform service discovery
3. Locate TX Power Service (0x1804)
4. Read TX Power Level characteristic (0x2A07)
5. Store value for ongoing path loss calculations
6. Enable path loss monitoring flag

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:106-146`

## 4. Threshold-Based Detection

### Defining Thresholds

The example uses hardcoded thresholds based on empirical testing:

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:24-30`

```c
/* Note: Path loss is calculated using formula : threshold - RSSI value
 *       by default threshold is kept -128 as per the spec
 *       high_threshold and low_threshold are hardcoded after testing and noting
 *       RSSI values when distance between devices are less and more.
 */
static int8_t high_threshold = -70;
static int8_t low_threshold = -100;
```

### Threshold Logic

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:619-634`

```c
if ((conn_peer[i].val_handle != 0) &&
        (path_loss > high_threshold || path_loss < low_threshold)) {

    if (path_loss < low_threshold) {
        path_loss = 0;  // Stop alert
    }

    rc = ble_gattc_write_no_rsp_flat(i, conn_peer[i].val_handle,
                                     &path_loss, sizeof(path_loss));
    if (rc != 0) {
        MODLOG_DFLT(ERROR, "Error: Failed to write characteristic; rc=%d\n", rc);
    } else {
        MODLOG_DFLT(INFO, "Write to alert level characteristis done");
    }
}
```

### Proximity Zones

**Recommended threshold configuration:**

```c
// For RSSI-based thresholds (typical values)
#define RSSI_THRESHOLD_IMMEDIATE    -50  // < 0.5m - very close
#define RSSI_THRESHOLD_NEAR         -70  // < 2m - nearby
#define RSSI_THRESHOLD_FAR          -90  // < 10m - far but detectable

// For path loss-based thresholds (depends on TX power)
#define PATH_LOSS_THRESHOLD_HIGH    -70  // Device moved far
#define PATH_LOSS_THRESHOLD_LOW     -100 // Device very close or out of range
```

### Implementing Zone Detection

```c
typedef enum {
    PROXIMITY_IMMEDIATE,  // Very close (< 0.5m)
    PROXIMITY_NEAR,       // Nearby (0.5m - 2m)
    PROXIMITY_FAR,        // Far (2m - 10m)
    PROXIMITY_UNKNOWN     // Out of range or unreliable
} proximity_zone_t;

proximity_zone_t get_proximity_zone(int8_t rssi) {
    if (rssi >= RSSI_THRESHOLD_IMMEDIATE) {
        return PROXIMITY_IMMEDIATE;
    } else if (rssi >= RSSI_THRESHOLD_NEAR) {
        return PROXIMITY_NEAR;
    } else if (rssi >= RSSI_THRESHOLD_FAR) {
        return PROXIMITY_FAR;
    } else {
        return PROXIMITY_UNKNOWN;
    }
}
```

### Hysteresis for Stability

Implement hysteresis to prevent rapid zone changes:

```c
#define RSSI_HYSTERESIS 5  // dBm

typedef struct {
    proximity_zone_t current_zone;
    int8_t last_rssi;
    uint32_t zone_entry_time;
    uint32_t min_zone_duration_ms;
} proximity_state_t;

void update_proximity_zone(proximity_state_t *state, int8_t new_rssi) {
    proximity_zone_t new_zone = get_proximity_zone(new_rssi);

    // Only change zone if RSSI difference exceeds hysteresis
    if (abs(new_rssi - state->last_rssi) > RSSI_HYSTERESIS) {
        uint32_t time_in_zone = get_time_ms() - state->zone_entry_time;

        // Require minimum time in zone before allowing change
        if (time_in_zone >= state->min_zone_duration_ms) {
            state->current_zone = new_zone;
            state->zone_entry_time = get_time_ms();
        }
    }

    state->last_rssi = new_rssi;
}
```

## 5. Continuous Monitoring

### RSSI Polling Task

The example uses a dedicated FreeRTOS task for continuous RSSI monitoring:

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:597-639`

```c
void
ble_prox_cent_path_loss_task(void *pvParameters)
{
    int8_t rssi;
    int rc;
    int path_loss;

    while (1) {
        for (int i = 0; i <= MYNEWT_VAL(BLE_MAX_CONNECTIONS); i++) {
            if (conn_peer[i].calc_path_loss) {
                MODLOG_DFLT(INFO, "Connection handle : %d", i);
                rc = ble_gap_conn_rssi(i, &rssi);
                if (rc == 0) {
                    MODLOG_DFLT(INFO, "Current RSSI = %d", rssi);
                } else {
                    MODLOG_DFLT(ERROR, "Failed to get current RSSI");
                }

                path_loss = tx_pwr_lvl - rssi;
                MODLOG_DFLT(INFO, "path loss = %d pwr lvl = %d rssi = %d",
                            path_loss, tx_pwr_lvl, rssi);

                if ((conn_peer[i].val_handle != 0) &&
                        (path_loss > high_threshold || path_loss < low_threshold)) {

                    if (path_loss < low_threshold) {
                        path_loss = 0;
                    }

                    rc = ble_gattc_write_no_rsp_flat(i, conn_peer[i].val_handle,
                                                     &path_loss, sizeof(path_loss));
                    if (rc != 0) {
                        MODLOG_DFLT(ERROR, "Error: Failed to write characteristic; rc=%d\n",
                                    rc);
                    } else {
                        MODLOG_DFLT(INFO, "Write to alert level characteristis done");
                    }
                }
            }
        }
        vTaskDelay(1000 / portTICK_PERIOD_MS);  // Poll every 1 second
    }
}
```

### Task Creation

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:685-687`

```c
/* Task for calculating path loss */
xTaskCreate(ble_prox_cent_path_loss_task, "ble_prox_cent_path_loss_task",
            4096, NULL, 10, NULL);
```

### Polling Interval Recommendations

| Use Case | Interval | Rationale |
|----------|----------|-----------|
| Real-time proximity | 100-250ms | Responsive but CPU intensive |
| General monitoring | 500-1000ms | Good balance (example uses 1s) |
| Battery saving | 2-5s | Reduces power consumption |
| Background tracking | 10-30s | Minimal power, delayed response |

### Reading RSSI

Use `ble_gap_conn_rssi()` to get current RSSI for a connection:

```c
int8_t rssi;
int rc = ble_gap_conn_rssi(conn_handle, &rssi);
if (rc == 0) {
    // RSSI successfully read
    ESP_LOGI(TAG, "RSSI: %d dBm", rssi);
} else {
    ESP_LOGE(TAG, "Failed to read RSSI: %d", rc);
}
```

### Multi-Device Monitoring

The example supports multiple concurrent connections:

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:21-22`

```c
static struct ble_prox_cent_conn_peer conn_peer[MYNEWT_VAL(BLE_MAX_CONNECTIONS) + 1];
static struct ble_prox_cent_link_lost_peer disconn_peer[MYNEWT_VAL(BLE_MAX_CONNECTIONS) + 1];
```

Each connection tracks its own:
- Path loss calculation state (`calc_path_loss`)
- Alert characteristic handle (`val_handle`)
- Link loss state

**Data Structure Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/ble_prox_cent.h:33-41`

```c
struct ble_prox_cent_conn_peer {
    uint16_t val_handle;
    bool calc_path_loss;
};

struct ble_prox_cent_link_lost_peer {
    uint8_t *addr;
    bool link_lost;
};
```

## 6. Signal Smoothing Techniques

RSSI values are inherently noisy and require filtering for stable proximity detection.

### Moving Average Filter (Simple)

**Best for:** General purpose, easy to implement

```c
#define RSSI_SAMPLES 5

typedef struct {
    int8_t samples[RSSI_SAMPLES];
    uint8_t index;
    uint8_t count;
} rssi_filter_t;

void rssi_filter_init(rssi_filter_t *filter) {
    memset(filter, 0, sizeof(rssi_filter_t));
}

int8_t rssi_filter_update(rssi_filter_t *filter, int8_t new_rssi) {
    filter->samples[filter->index] = new_rssi;
    filter->index = (filter->index + 1) % RSSI_SAMPLES;

    if (filter->count < RSSI_SAMPLES) {
        filter->count++;
    }

    // Calculate average
    int32_t sum = 0;
    for (uint8_t i = 0; i < filter->count; i++) {
        sum += filter->samples[i];
    }

    return (int8_t)(sum / filter->count);
}
```

### Weighted Moving Average

**Best for:** More responsive to recent changes

```c
#define ALPHA 25  // Weight percentage for new sample (0-100)

int8_t rssi_weighted_avg(int8_t current_avg, int8_t new_sample) {
    // weighted_avg = (ALPHA * new_sample + (100 - ALPHA) * current_avg) / 100
    return (int8_t)(((int32_t)ALPHA * new_sample +
                     (100 - ALPHA) * current_avg) / 100);
}
```

### Exponential Moving Average (EMA)

**Best for:** Smooth response with minimal memory

```c
#define EMA_ALPHA 0.3f  // Smoothing factor (0.0 - 1.0)

float rssi_ema_update(float previous_ema, int8_t new_rssi) {
    return EMA_ALPHA * new_rssi + (1.0f - EMA_ALPHA) * previous_ema;
}
```

### Median Filter

**Best for:** Removing outliers and spikes

```c
#define MEDIAN_SAMPLES 5

typedef struct {
    int8_t samples[MEDIAN_SAMPLES];
    uint8_t index;
    uint8_t count;
} median_filter_t;

int compare_int8(const void *a, const void *b) {
    return (*(int8_t*)a - *(int8_t*)b);
}

int8_t rssi_median_update(median_filter_t *filter, int8_t new_rssi) {
    filter->samples[filter->index] = new_rssi;
    filter->index = (filter->index + 1) % MEDIAN_SAMPLES;

    if (filter->count < MEDIAN_SAMPLES) {
        filter->count++;
    }

    // Sort samples and return median
    int8_t sorted[MEDIAN_SAMPLES];
    memcpy(sorted, filter->samples, filter->count);
    qsort(sorted, filter->count, sizeof(int8_t), compare_int8);

    return sorted[filter->count / 2];
}
```

### Kalman Filter (Advanced)

**Best for:** Optimal smoothing with predictive capability

```c
typedef struct {
    float estimate;      // Current state estimate
    float error_cov;     // Estimation error covariance
    float process_var;   // Process variance (Q)
    float measure_var;   // Measurement variance (R)
} kalman_filter_t;

void kalman_init(kalman_filter_t *kf, float initial_estimate,
                 float process_variance, float measurement_variance) {
    kf->estimate = initial_estimate;
    kf->error_cov = 1.0f;
    kf->process_var = process_variance;
    kf->measure_var = measurement_variance;
}

float kalman_update(kalman_filter_t *kf, float measurement) {
    // Prediction update
    kf->error_cov = kf->error_cov + kf->process_var;

    // Measurement update
    float kalman_gain = kf->error_cov / (kf->error_cov + kf->measure_var);
    kf->estimate = kf->estimate + kalman_gain * (measurement - kf->estimate);
    kf->error_cov = (1.0f - kalman_gain) * kf->error_cov;

    return kf->estimate;
}

// Usage example:
kalman_filter_t rssi_filter;
kalman_init(&rssi_filter, -60.0f, 0.5f, 5.0f);

int8_t filtered_rssi = (int8_t)kalman_update(&rssi_filter, (float)raw_rssi);
```

### Combined Filtering Approach

**Recommended for production:**

```c
typedef struct {
    median_filter_t median;
    float ema_value;
    bool initialized;
} rssi_combined_filter_t;

int8_t rssi_combined_filter_update(rssi_combined_filter_t *filter, int8_t new_rssi) {
    // First, remove outliers with median filter
    int8_t median_rssi = rssi_median_update(&filter->median, new_rssi);

    // Then smooth with EMA
    if (!filter->initialized) {
        filter->ema_value = (float)median_rssi;
        filter->initialized = true;
    }

    filter->ema_value = rssi_ema_update(filter->ema_value, median_rssi);

    return (int8_t)(filter->ema_value + 0.5f);  // Round to nearest integer
}
```

### Filter Selection Guidelines

| Scenario | Recommended Filter | Why |
|----------|-------------------|-----|
| Static device | Moving Average (5-10 samples) | Simple, stable |
| Mobile device | EMA (α=0.2-0.3) | Responsive to movement |
| Noisy environment | Median (5-7 samples) | Rejects outliers |
| Critical applications | Kalman | Optimal but complex |
| General use | Combined (Median + EMA) | Best balance |

## 7. Practical Distance Estimation

### Log-Distance Path Loss Model

The most common model for BLE distance estimation:

```
path_loss = path_loss_at_1m + 10 * n * log10(distance)
```

Where:
- `path_loss_at_1m`: Measured path loss at 1 meter (typically 40-50 dB)
- `n`: Path loss exponent (2.0 in free space, 2.5-4.0 in buildings)
- `distance`: Distance in meters

### Solving for Distance

```c
float calculate_distance(int8_t rssi, int8_t tx_power, float n) {
    // distance = 10 ^ ((tx_power - rssi - path_loss_at_1m) / (10 * n))
    // Simplified: assume tx_power - path_loss_at_1m = A (measured constant)

    float ratio = (float)(tx_power - rssi) / (10.0f * n);
    return powf(10.0f, ratio);
}

// Example usage:
float distance = calculate_distance(rssi, -59, 2.5f);  // -59 dBm at 1m, n=2.5
```

### Calibration for Accuracy

**Step 1: Measure Reference RSSI**

```c
#define RSSI_AT_1_METER -59  // Measure this empirically

// Place devices exactly 1 meter apart
// Record RSSI over 30 seconds
// Average the results
```

**Step 2: Determine Path Loss Exponent**

```c
// Measure RSSI at multiple known distances (1m, 2m, 5m, 10m)
// Calculate n using linear regression on log-transformed data

float calculate_path_loss_exponent(float distance1, int8_t rssi1,
                                   float distance2, int8_t rssi2) {
    // n = (rssi1 - rssi2) / (10 * log10(distance2/distance1))
    float rssi_diff = (float)(rssi1 - rssi2);
    float log_dist_ratio = log10f(distance2 / distance1);
    return rssi_diff / (10.0f * log_dist_ratio);
}
```

**Step 3: Implement Calibrated Distance Function**

```c
#define MEASURED_POWER_AT_1M -59.0f  // Calibrated
#define PATH_LOSS_EXPONENT 2.8f      // Calibrated

float get_estimated_distance(int8_t rssi) {
    if (rssi == 0) {
        return -1.0f;  // Invalid
    }

    float ratio = (MEASURED_POWER_AT_1M - (float)rssi) / (10.0f * PATH_LOSS_EXPONENT);
    float distance = powf(10.0f, ratio);

    // Clamp to reasonable range
    if (distance > 100.0f) distance = 100.0f;
    if (distance < 0.1f) distance = 0.1f;

    return distance;
}
```

### Distance Estimation with Filtering

```c
typedef struct {
    rssi_combined_filter_t rssi_filter;
    float last_distance;
    uint32_t last_update_time;
} distance_estimator_t;

float estimate_distance_filtered(distance_estimator_t *est, int8_t raw_rssi) {
    // Filter RSSI first
    int8_t filtered_rssi = rssi_combined_filter_update(&est->rssi_filter, raw_rssi);

    // Calculate distance
    float distance = get_estimated_distance(filtered_rssi);

    // Apply temporal smoothing (avoid sudden jumps)
    uint32_t now = get_time_ms();
    if (est->last_update_time != 0) {
        float time_diff = (now - est->last_update_time) / 1000.0f;  // seconds
        float max_speed = 2.0f;  // meters per second (walking speed)
        float max_distance_change = max_speed * time_diff;

        if (fabsf(distance - est->last_distance) > max_distance_change) {
            // Limit rate of change
            if (distance > est->last_distance) {
                distance = est->last_distance + max_distance_change;
            } else {
                distance = est->last_distance - max_distance_change;
            }
        }
    }

    est->last_distance = distance;
    est->last_update_time = now;

    return distance;
}
```

### Accuracy Expectations

| Distance | Typical Error | Notes |
|----------|--------------|-------|
| 0-1m | ±0.3m | Best accuracy |
| 1-3m | ±0.5-1m | Good reliability |
| 3-10m | ±2-3m | Moderate reliability |
| 10m+ | ±5m+ | Poor, use zones only |

**Important:** Distance estimation degrades significantly beyond 10 meters. For most applications, use proximity zones rather than absolute distance values.

### Practical Implementation Example

```c
proximity_zone_t get_proximity_from_distance(float distance) {
    if (distance < 0.0f) {
        return PROXIMITY_UNKNOWN;
    } else if (distance < 0.5f) {
        return PROXIMITY_IMMEDIATE;
    } else if (distance < 2.0f) {
        return PROXIMITY_NEAR;
    } else if (distance < 10.0f) {
        return PROXIMITY_FAR;
    } else {
        return PROXIMITY_UNKNOWN;
    }
}
```

## 8. Link Loss Detection

The example implements comprehensive link loss monitoring:

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:641-652`

```c
void
ble_prox_cent_link_loss_task(void *pvParameters)
{
    while (1) {
        for (int i = 0; i <= MYNEWT_VAL(BLE_MAX_CONNECTIONS); i++) {
            if (disconn_peer[i].link_lost && disconn_peer[i].addr != NULL) {
                MODLOG_DFLT(INFO, "Link lost for device with conn_handle %d", i);
            }
        }
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
}
```

### Handling Disconnection Events

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:492-520`

```c
case BLE_GAP_EVENT_DISCONNECT:
    /* Connection terminated. */
    MODLOG_DFLT(INFO, "disconnect; reason=%d ", event->disconnect.reason);
    print_conn_desc(&event->disconnect.conn);
    MODLOG_DFLT(INFO, "\n");

    /* Start the link loss alert for this connection handle */
    for (int i = 0; i <= MYNEWT_VAL(BLE_MAX_CONNECTIONS); i++) {
        if (disconn_peer[i].addr == NULL) {
            disconn_peer[i].addr = (uint8_t *)malloc(BLE_ADDR_LEN * sizeof(uint8_t));
            if (disconn_peer[i].addr == NULL) {
                return BLE_HS_ENOMEM;
            }
            memcpy(disconn_peer[i].addr, &event->disconnect.conn.peer_id_addr.val,
                   BLE_ADDR_LEN);
            disconn_peer[i].link_lost = true;
            break;
        }
    }
    /* Stop calculating path loss, restart once connection is established again */
    conn_peer[event->disconnect.conn.conn_handle].calc_path_loss = false;
    conn_peer[event->disconnect.conn.conn_handle].val_handle = 0;

    /* Forget about peer. */
    peer_delete(event->disconnect.conn.conn_handle);

    /* Resume scanning. */
    ble_prox_cent_scan();
    return 0;
```

### Reconnection Handling

**File Reference:** `ESP-IDF examples/bluetooth/nimble/ble_proximity_sensor/proximity_sensor_cent/main/main.c:447-458`

```c
/* Check if this device is reconnected */
for (int i = 0; i <= MYNEWT_VAL(BLE_MAX_CONNECTIONS); i++) {
    if (disconn_peer[i].addr != NULL) {
        if (memcmp(disconn_peer[i].addr, &desc.peer_id_addr.val, BLE_ADDR_LEN)) {
            /* Peer reconnected. Stop alert for this peer */
            free(disconn_peer[i].addr);
            disconn_peer[i].addr = NULL;
            disconn_peer[i].link_lost = false;
            break;
        }
    }
}
```

## 9. Complete Implementation Example

### Data Structures

```c
#define MAX_MONITORED_DEVICES 5

typedef struct {
    uint16_t conn_handle;
    uint8_t addr[6];
    int8_t tx_power;
    bool active;

    // RSSI monitoring
    rssi_combined_filter_t rssi_filter;
    int8_t last_rssi;

    // Proximity detection
    proximity_zone_t current_zone;
    proximity_zone_t previous_zone;
    uint32_t zone_entry_time;

    // Distance estimation
    float estimated_distance;

    // Link monitoring
    uint32_t last_seen_time;
    bool link_lost;
} monitored_device_t;

typedef struct {
    monitored_device_t devices[MAX_MONITORED_DEVICES];
    uint8_t device_count;

    // Configuration
    uint32_t poll_interval_ms;
    float path_loss_exponent;
    int8_t rssi_at_1m;
} proximity_monitor_t;
```

### Initialization

```c
void proximity_monitor_init(proximity_monitor_t *monitor) {
    memset(monitor, 0, sizeof(proximity_monitor_t));

    // Default configuration
    monitor->poll_interval_ms = 1000;
    monitor->path_loss_exponent = 2.5f;
    monitor->rssi_at_1m = -59;

    // Initialize filters for all device slots
    for (int i = 0; i < MAX_MONITORED_DEVICES; i++) {
        monitor->devices[i].active = false;
    }
}
```

### Adding a Device

```c
int proximity_monitor_add_device(proximity_monitor_t *monitor,
                                 uint16_t conn_handle,
                                 const uint8_t *addr,
                                 int8_t tx_power) {
    if (monitor->device_count >= MAX_MONITORED_DEVICES) {
        return -1;  // No space
    }

    // Find empty slot
    for (int i = 0; i < MAX_MONITORED_DEVICES; i++) {
        if (!monitor->devices[i].active) {
            monitored_device_t *dev = &monitor->devices[i];

            dev->conn_handle = conn_handle;
            memcpy(dev->addr, addr, 6);
            dev->tx_power = tx_power;
            dev->active = true;
            dev->current_zone = PROXIMITY_UNKNOWN;
            dev->previous_zone = PROXIMITY_UNKNOWN;
            dev->zone_entry_time = get_time_ms();
            dev->last_seen_time = get_time_ms();
            dev->link_lost = false;

            // Initialize filters
            memset(&dev->rssi_filter, 0, sizeof(rssi_combined_filter_t));

            monitor->device_count++;
            return i;  // Return device index
        }
    }

    return -1;
}
```

### Monitoring Task

```c
void proximity_monitor_task(void *pvParameters) {
    proximity_monitor_t *monitor = (proximity_monitor_t *)pvParameters;
    int8_t rssi;
    int rc;

    while (1) {
        uint32_t now = get_time_ms();

        for (int i = 0; i < MAX_MONITORED_DEVICES; i++) {
            monitored_device_t *dev = &monitor->devices[i];

            if (!dev->active) {
                continue;
            }

            // Read RSSI
            rc = ble_gap_conn_rssi(dev->conn_handle, &rssi);
            if (rc != 0) {
                ESP_LOGW(TAG, "Failed to read RSSI for device %d", i);

                // Check for timeout
                if ((now - dev->last_seen_time) > 10000) {  // 10 second timeout
                    dev->link_lost = true;
                    ESP_LOGW(TAG, "Device %d link lost (timeout)", i);
                }
                continue;
            }

            dev->last_seen_time = now;
            dev->last_rssi = rssi;

            // Filter RSSI
            int8_t filtered_rssi = rssi_combined_filter_update(&dev->rssi_filter, rssi);

            // Calculate path loss
            int path_loss = dev->tx_power - filtered_rssi;

            // Estimate distance
            dev->estimated_distance = get_estimated_distance(filtered_rssi);

            // Update proximity zone
            proximity_zone_t new_zone = get_proximity_from_distance(dev->estimated_distance);

            if (new_zone != dev->current_zone) {
                ESP_LOGI(TAG, "Device %d zone changed: %d -> %d (RSSI: %d, distance: %.2fm)",
                        i, dev->current_zone, new_zone, filtered_rssi, dev->estimated_distance);

                dev->previous_zone = dev->current_zone;
                dev->current_zone = new_zone;
                dev->zone_entry_time = now;

                // Trigger zone change callback
                on_proximity_zone_changed(dev, dev->previous_zone, new_zone);
            }
        }

        vTaskDelay(monitor->poll_interval_ms / portTICK_PERIOD_MS);
    }
}
```

### Application Callback

```c
void on_proximity_zone_changed(monitored_device_t *device,
                                proximity_zone_t old_zone,
                                proximity_zone_t new_zone) {
    char addr_str[18];
    sprintf(addr_str, "%02x:%02x:%02x:%02x:%02x:%02x",
            device->addr[0], device->addr[1], device->addr[2],
            device->addr[3], device->addr[4], device->addr[5]);

    const char *zone_names[] = {"IMMEDIATE", "NEAR", "FAR", "UNKNOWN"};

    ESP_LOGI(TAG, "Device %s proximity: %s -> %s (%.2fm, RSSI: %d dBm)",
            addr_str,
            zone_names[old_zone],
            zone_names[new_zone],
            device->estimated_distance,
            device->last_rssi);

    // Application-specific actions
    switch (new_zone) {
        case PROXIMITY_IMMEDIATE:
            // Device very close - trigger immediate action
            trigger_immediate_action(device);
            break;

        case PROXIMITY_NEAR:
            // Device nearby - enable features
            enable_nearby_features(device);
            break;

        case PROXIMITY_FAR:
            // Device far - reduce activity
            reduce_activity(device);
            break;

        case PROXIMITY_UNKNOWN:
            // Lost connection or out of range
            handle_device_lost(device);
            break;
    }
}
```

## 10. Best Practices Summary

### Do's

1. **Always filter RSSI values** - Use median + EMA for best results
2. **Use proximity zones** - More reliable than exact distances
3. **Implement hysteresis** - Prevent rapid zone changes
4. **Calibrate for your environment** - Measure reference RSSI at 1m
5. **Poll at appropriate intervals** - 1 second is a good balance
6. **Handle disconnections gracefully** - Implement timeout and reconnection logic
7. **Use TX Power Service** - Read from GATT for accurate path loss
8. **Test in real conditions** - Lab results differ from real-world performance
9. **Log extensively during development** - Track RSSI patterns
10. **Consider environmental factors** - Different for indoor vs outdoor

### Don'ts

1. **Don't trust raw RSSI** - Always apply filtering
2. **Don't rely on precise distance** - Use zones instead
3. **Don't ignore outliers** - Use median filtering to remove them
4. **Don't use hardcoded TX power** - Read from device
5. **Don't poll too frequently** - Wastes power and CPU
6. **Don't assume linear relationship** - RSSI vs distance is logarithmic
7. **Don't forget calibration** - Each device/environment is different
8. **Don't ignore link loss** - Implement proper timeout handling
9. **Don't use single threshold** - Implement high/low thresholds
10. **Don't skip testing** - Test with movement, obstacles, and multiple devices

### Key Takeaways

- **RSSI is noisy** - Filtering is mandatory for stable results
- **Path loss is better than RSSI** - Normalizes for device differences
- **Zones > Distance** - Proximity zones are more reliable than exact meters
- **Calibration matters** - Measure reference values in your environment
- **Context is important** - Indoor/outdoor, obstacles, interference all affect results
- **Continuous monitoring** - Use dedicated task with appropriate polling interval
- **Handle edge cases** - Link loss, reconnection, out-of-range scenarios

## 11. Code References Summary

| Feature | File | Line(s) |
|---------|------|---------|
| Path loss calculation | main.c | 615 |
| High/low thresholds | main.c | 29-30 |
| TX power read callback | main.c | 36-53 |
| TX power GATT read | main.c | 68-88 |
| Path loss monitoring task | main.c | 597-639 |
| Link loss monitoring task | main.c | 641-652 |
| Disconnect handling | main.c | 492-520 |
| Reconnection handling | main.c | 447-458 |
| Data structures | ble_prox_cent.h | 33-41 |
| Service UUIDs | ble_prox_cent.h | 22-29 |

## 12. Further Reading

- Bluetooth Core Specification (Proximity Profile)
- ESP-IDF BLE API documentation
- Radio propagation models (Log-distance path loss)
- Kalman filtering for signal processing
- FreeRTOS task management best practices

---

**Document Version:** 1.0
**Last Updated:** 2025-12-23
**Based on:** ESP-IDF v5.5.1 proximity_sensor_cent example
