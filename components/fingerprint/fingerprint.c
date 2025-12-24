/**
 * Device Fingerprinting Implementation
 *
 * Parses BLE advertising data structures and computes stable fingerprints.
 */

#include "fingerprint.h"
#include "creature_storage.h"

#include <string.h>
#include "esp_log.h"
#include "mbedtls/sha256.h"

// Include ble_scanner types
#include "ble_scanner.h"

static const char *TAG = "fingerprint";

// Last processed fingerprint
static device_fingerprint_t s_last_fingerprint;

// Recently seen hashes cache (to avoid processing same device repeatedly)
#define RECENT_CACHE_SIZE 64
static uint8_t s_recent_hashes[RECENT_CACHE_SIZE][8];
static uint8_t s_recent_index = 0;
static bool s_recent_initialized = false;

// Check if hash was seen recently
static bool is_recently_seen(const uint8_t hash[8])
{
    if (!s_recent_initialized) {
        memset(s_recent_hashes, 0, sizeof(s_recent_hashes));
        s_recent_initialized = true;
    }

    for (int i = 0; i < RECENT_CACHE_SIZE; i++) {
        if (memcmp(s_recent_hashes[i], hash, 8) == 0) {
            return true;
        }
    }
    return false;
}

// Add hash to recently seen cache
static void mark_recently_seen(const uint8_t hash[8])
{
    memcpy(s_recent_hashes[s_recent_index], hash, 8);
    s_recent_index = (s_recent_index + 1) % RECENT_CACHE_SIZE;
}

// BLE Advertising Data Types (from Bluetooth Assigned Numbers)
#define AD_TYPE_FLAGS                   0x01
#define AD_TYPE_INCOMPLETE_16_UUID      0x02
#define AD_TYPE_COMPLETE_16_UUID        0x03
#define AD_TYPE_INCOMPLETE_32_UUID      0x04
#define AD_TYPE_COMPLETE_32_UUID        0x05
#define AD_TYPE_INCOMPLETE_128_UUID     0x06
#define AD_TYPE_COMPLETE_128_UUID       0x07
#define AD_TYPE_SHORTENED_NAME          0x08
#define AD_TYPE_COMPLETE_NAME           0x09
#define AD_TYPE_TX_POWER                0x0A
#define AD_TYPE_DEVICE_CLASS            0x0D
#define AD_TYPE_APPEARANCE              0x19
#define AD_TYPE_ADV_INTERVAL            0x1A
#define AD_TYPE_MANUFACTURER_DATA       0xFF

// Known manufacturer IDs
typedef struct {
    uint16_t id;
    const char *name;
} manufacturer_entry_t;

static const manufacturer_entry_t MANUFACTURERS[] = {
    { 0x004C, "Apple" },
    { 0x0006, "Microsoft" },
    { 0x00E0, "Google" },
    { 0x0075, "Samsung" },
    { 0x001D, "Qualcomm" },
    { 0x0087, "Garmin" },
    { 0x0157, "Huawei" },
    { 0x00D2, "Bose" },
    { 0x038F, "Xiaomi" },
    { 0x0310, "Fitbit" },
    { 0x0499, "Ruuvi" },
    { 0x0059, "Nordic Semiconductor" },
    { 0x0046, "Sony" },
    { 0x0002, "Intel" },
    { 0x000F, "Broadcom" },
    { 0, NULL }
};

/**
 * Check if an Apple device should be filtered (beacons, AirPods, etc.)
 * These devices advertise as connectable but we don't want to collect them.
 *
 * Returns true if device should be SKIPPED (not collected)
 */
static bool should_filter_apple_device(const fingerprint_features_t *features)
{
    if (features->manufacturer_id != 0x004C) {
        return false;  // Not Apple
    }

    // If device has a user-visible name, it's probably a real device the user owns
    // (e.g., "John's MacBook Pro", "Living Room Apple TV")
    if (features->device_name[0] != '\0') {
        return false;  // Keep named devices
    }

    // Check Apple continuity protocol type byte
    if (features->manufacturer_data_len >= 1) {
        uint8_t type = features->manufacturer_data[0];
        switch (type) {
            case 0x02:  // iBeacon
            case 0x05:  // AirDrop
            case 0x07:  // AirPods (proximity pairing)
            case 0x09:  // AirPlay Target
            case 0x10:  // Proximity Pairing (AirPods Pro, etc.)
            case 0x12:  // FindMy / Offline Finding
            case 0x0C:  // Handoff
            case 0x0F:  // Nearby Info
            case 0x06:  // HomeKit
            case 0x08:  // Hey Siri
            case 0x0B:  // Magic Switch
            case 0x0D:  // Instant Hotspot
            case 0x0E:  // Wi-Fi Settings
                ESP_LOGD(TAG, "Filtering Apple continuity beacon type 0x%02X", type);
                return true;  // Filter these
        }
    }

    return false;  // Keep other Apple devices
}

// Device type based on appearance
typedef struct {
    uint16_t appearance;
    const char *type;
} appearance_entry_t;

static const appearance_entry_t APPEARANCES[] = {
    { 0x0040, "Phone" },
    { 0x0080, "Computer" },
    { 0x00C0, "Watch" },
    { 0x00C1, "Sports Watch" },
    { 0x0100, "Clock" },
    { 0x0140, "Display" },
    { 0x0180, "Remote Control" },
    { 0x01C0, "Eye Glasses" },
    { 0x0200, "Tag" },
    { 0x0240, "Keyring" },
    { 0x0280, "Media Player" },
    { 0x02C0, "Barcode Scanner" },
    { 0x0300, "Thermometer" },
    { 0x0340, "Heart Rate Sensor" },
    { 0x0380, "Blood Pressure" },
    { 0x03C0, "HID" },
    { 0x03C1, "Keyboard" },
    { 0x03C2, "Mouse" },
    { 0x03C3, "Joystick" },
    { 0x03C4, "Gamepad" },
    { 0x0440, "Glucose Meter" },
    { 0x0480, "Running Sensor" },
    { 0x04C0, "Cycling Sensor" },
    { 0x0540, "Pulse Oximeter" },
    { 0x0580, "Weight Scale" },
    { 0x05C0, "Personal Mobility" },
    { 0x0640, "Insulin Pump" },
    { 0x0680, "Medication Delivery" },
    { 0x0700, "Outdoor Sports" },
    { 0x0780, "Indoor Positioning" },
    { 0x0800, "Generic" },
    { 0x0840, "Hearing Aid" },
    { 0x0880, "Audio Sink" },
    { 0x08C0, "Audio Source" },
    { 0, NULL }
};

/**
 * Parse advertising data and extract features
 */
static void parse_adv_data(const uint8_t *data, uint8_t len, fingerprint_features_t *features)
{
    uint8_t pos = 0;

    while (pos < len) {
        uint8_t field_len = data[pos];
        if (field_len == 0 || pos + field_len >= len) {
            break;
        }

        uint8_t ad_type = data[pos + 1];
        const uint8_t *field_data = &data[pos + 2];
        uint8_t data_len = field_len - 1;

        switch (ad_type) {
            case AD_TYPE_COMPLETE_NAME:
            case AD_TYPE_SHORTENED_NAME:
                if (data_len < sizeof(features->device_name)) {
                    memcpy(features->device_name, field_data, data_len);
                    features->device_name[data_len] = '\0';
                }
                break;

            case AD_TYPE_APPEARANCE:
                if (data_len >= 2) {
                    features->appearance = field_data[0] | (field_data[1] << 8);
                }
                break;

            case AD_TYPE_TX_POWER:
                if (data_len >= 1) {
                    features->tx_power = (int8_t)field_data[0];
                }
                break;

            case AD_TYPE_MANUFACTURER_DATA:
                if (data_len >= 2) {
                    features->manufacturer_id = field_data[0] | (field_data[1] << 8);
                    uint8_t mfr_data_len = data_len - 2;
                    if (mfr_data_len > sizeof(features->manufacturer_data)) {
                        mfr_data_len = sizeof(features->manufacturer_data);
                    }
                    memcpy(features->manufacturer_data, &field_data[2], mfr_data_len);
                    features->manufacturer_data_len = mfr_data_len;
                }
                break;

            case AD_TYPE_INCOMPLETE_16_UUID:
            case AD_TYPE_COMPLETE_16_UUID:
                for (int i = 0; i + 1 < data_len && features->service_uuids_16_count < 16; i += 2) {
                    features->service_uuids_16[features->service_uuids_16_count++] =
                        field_data[i] | (field_data[i + 1] << 8);
                }
                break;

            case AD_TYPE_INCOMPLETE_128_UUID:
            case AD_TYPE_COMPLETE_128_UUID:
                for (int i = 0; i + 15 < data_len && features->service_uuids_128_count < 4; i += 16) {
                    memcpy(features->service_uuids_128[features->service_uuids_128_count++],
                           &field_data[i], 16);
                }
                break;

            case AD_TYPE_ADV_INTERVAL:
                if (data_len >= 2) {
                    uint16_t interval = field_data[0] | (field_data[1] << 8);
                    features->adv_interval_ms = (interval * 625) / 1000;  // Convert to ms
                }
                break;
        }

        pos += field_len + 1;
    }
}

/**
 * Check if MAC address appears to be randomized
 */
static bool is_random_mac(const uint8_t addr[6], uint8_t addr_type)
{
    // Address type 1 = Random
    if (addr_type == 1) {
        return true;
    }

    // Check for locally administered bit (bit 1 of first byte)
    if (addr[0] & 0x02) {
        return true;
    }

    return false;
}

esp_err_t fingerprint_init(void)
{
    ESP_LOGI(TAG, "Fingerprint engine initialized");
    memset(&s_last_fingerprint, 0, sizeof(s_last_fingerprint));
    return ESP_OK;
}

bool fingerprint_process_scan(const ble_scan_result_t *scan)
{
    if (!scan) {
        return false;
    }

    fingerprint_features_t features = {0};

    // Extract MAC-based features
    memcpy(features.oui, scan->addr, 3);
    features.is_random_addr = is_random_mac(scan->addr, scan->addr_type);
    features.rssi_avg = scan->rssi;
    features.tx_power = -127;  // Invalid default

    // Parse advertising data
    if (scan->adv_data_len > 0) {
        parse_adv_data(scan->adv_data, scan->adv_data_len, &features);
    }

    // Parse scan response data if present
    if (scan->scan_rsp_len > 0) {
        parse_adv_data(scan->scan_rsp_data, scan->scan_rsp_len, &features);
    }

    // Filter out Apple beacons and continuity devices (AirPods, FindMy, etc.)
    if (should_filter_apple_device(&features)) {
        return false;
    }

    // Compute fingerprint hash
    uint8_t hash[8];
    fingerprint_compute_hash(&features, hash);

    // Quick check: skip if we've seen this hash recently (reduces CPU load)
    if (is_recently_seen(hash)) {
        return false;  // Already processed recently
    }

    // Mark as seen immediately to prevent duplicate processing
    mark_recently_seen(hash);

    // Check if this is a new creature (not in persistent storage)
    bool is_new = !creature_storage_exists(hash);

    // Update last fingerprint
    memcpy(s_last_fingerprint.hash, hash, 8);
    s_last_fingerprint.features = features;

    // Calculate confidence based on feature richness
    uint8_t confidence = 20;  // Base confidence
    if (features.device_name[0]) confidence += 25;
    if (features.manufacturer_id) confidence += 20;
    if (features.manufacturer_data_len > 2) confidence += 15;
    if (features.service_uuids_16_count > 0) confidence += 10;
    if (features.appearance) confidence += 10;
    if (confidence > 100) confidence = 100;
    s_last_fingerprint.confidence = confidence;

    if (is_new) {
        ESP_LOGI(TAG, "New creature! Hash: %02X%02X%02X%02X... Name: '%s' Mfr: 0x%04X Conf: %d%%",
                 hash[0], hash[1], hash[2], hash[3],
                 features.device_name[0] ? features.device_name : "(none)",
                 features.manufacturer_id,
                 confidence);

        // Store the new creature
        creature_storage_add(&s_last_fingerprint);
    }

    return is_new;
}

const device_fingerprint_t* fingerprint_get_last(void)
{
    return &s_last_fingerprint;
}

void fingerprint_compute_hash(const fingerprint_features_t *features, uint8_t hash_out[8])
{
    // Create a buffer of stable identifying features
    uint8_t buffer[256];
    size_t pos = 0;

    // Include OUI (often preserved even in randomized MACs)
    memcpy(&buffer[pos], features->oui, 3);
    pos += 3;

    // Include manufacturer ID and data (very stable identifier)
    buffer[pos++] = features->manufacturer_id & 0xFF;
    buffer[pos++] = (features->manufacturer_id >> 8) & 0xFF;
    memcpy(&buffer[pos], features->manufacturer_data, features->manufacturer_data_len);
    pos += features->manufacturer_data_len;

    // Include service UUIDs
    for (int i = 0; i < features->service_uuids_16_count; i++) {
        buffer[pos++] = features->service_uuids_16[i] & 0xFF;
        buffer[pos++] = (features->service_uuids_16[i] >> 8) & 0xFF;
    }

    // Include 128-bit UUIDs
    for (int i = 0; i < features->service_uuids_128_count; i++) {
        memcpy(&buffer[pos], features->service_uuids_128[i], 16);
        pos += 16;
    }

    // Include appearance
    buffer[pos++] = features->appearance & 0xFF;
    buffer[pos++] = (features->appearance >> 8) & 0xFF;

    // Compute SHA-256 and truncate to 64 bits
    uint8_t sha256[32];
    mbedtls_sha256(buffer, pos, sha256, 0);

    // Take first 8 bytes as fingerprint
    memcpy(hash_out, sha256, 8);
}

const char* fingerprint_get_device_type(const device_fingerprint_t *fp)
{
    if (!fp) return "Unknown";

    // Check appearance first
    if (fp->features.appearance) {
        uint16_t category = fp->features.appearance & 0xFFC0;  // Category is upper bits
        for (const appearance_entry_t *e = APPEARANCES; e->type; e++) {
            if (e->appearance == category || e->appearance == fp->features.appearance) {
                return e->type;
            }
        }
    }

    // Infer from service UUIDs
    for (int i = 0; i < fp->features.service_uuids_16_count; i++) {
        uint16_t uuid = fp->features.service_uuids_16[i];
        switch (uuid) {
            case 0x180D: return "Heart Rate Monitor";
            case 0x180F: return "Battery Service";
            case 0x1812: return "HID Device";
            case 0x1802: return "Immediate Alert";
            case 0x1803: return "Link Loss";
            case 0x1804: return "TX Power";
            case 0x180A: return "Device Info";
            case 0x1801: return "GATT Service";
            case 0xFE9F: return "Google Fast Pair";
            case 0xFD6F: return "Exposure Notification";
        }
    }

    // Infer from manufacturer
    switch (fp->features.manufacturer_id) {
        case 0x004C:  // Apple
            // Check for specific Apple device types from manufacturer data
            if (fp->features.manufacturer_data_len >= 2) {
                uint8_t type = fp->features.manufacturer_data[0];
                switch (type) {
                    case 0x02: return "iBeacon";
                    case 0x05: return "AirDrop";
                    case 0x07: return "AirPods";
                    case 0x09: return "AirPlay";
                    case 0x10: return "AirPods Pro";
                    case 0x12: return "FindMy";
                    case 0x0C: return "Handoff";
                }
            }
            return "Apple Device";
        case 0x0006: return "Windows Device";
        case 0x00E0: return "Android Device";
        case 0x0075: return "Samsung Device";
        case 0x0310: return "Fitbit";
        case 0x0087: return "Garmin";
    }

    // Check device name patterns
    const char *name = fp->features.device_name;
    if (name[0]) {
        if (strstr(name, "AirPods")) return "AirPods";
        if (strstr(name, "Watch")) return "Smartwatch";
        if (strstr(name, "Band")) return "Fitness Band";
        if (strstr(name, "Tile")) return "Tracker";
        if (strstr(name, "TV")) return "Smart TV";
        if (strstr(name, "Speaker")) return "Speaker";
        if (strstr(name, "Headphone")) return "Headphones";
        if (strstr(name, "Buds")) return "Earbuds";
    }

    return "BLE Device";
}

const char* fingerprint_get_manufacturer(const device_fingerprint_t *fp)
{
    if (!fp) return "Unknown";

    // Check manufacturer ID
    for (const manufacturer_entry_t *e = MANUFACTURERS; e->name; e++) {
        if (e->id == fp->features.manufacturer_id) {
            return e->name;
        }
    }

    // Try to infer from OUI (first 3 bytes of MAC)
    // This is less reliable but sometimes works
    uint32_t oui = (fp->features.oui[0] << 16) |
                   (fp->features.oui[1] << 8) |
                   fp->features.oui[2];

    // Some common OUI prefixes
    switch (oui & 0xFFFFFF) {
        case 0x001E52: return "Apple";
        case 0x7C6D62: return "Apple";
        case 0x58E28F: return "Samsung";
        case 0xAC3743: return "Samsung";
        case 0x88366C: return "Google";
    }

    return "Unknown";
}
