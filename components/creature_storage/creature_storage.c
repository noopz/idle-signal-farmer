/**
 * Creature Storage Implementation
 *
 * Uses in-memory hash table with periodic SD card persistence.
 */

#include "creature_storage.h"
#include "fingerprint.h"
#include "catch_queue.h"
#include "sdcard.h"

#include <string.h>
#include <stdio.h>
#include <inttypes.h>
#include <sys/stat.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "cJSON.h"

static const char *TAG = "creature_storage";

// Maximum creatures to store in memory
#define MAX_CREATURES 1000

// DEBUG: Limit creatures for testing (set to 0 to disable limit)
#define DEBUG_MAX_CREATURES 0

// Hash table for fast lookup
#define HASH_TABLE_SIZE 256

typedef struct creature_node {
    creature_record_t record;
    struct creature_node *next;
} creature_node_t;

static creature_node_t *s_hash_table[HASH_TABLE_SIZE] = {0};
static creature_node_t s_creature_pool[MAX_CREATURES];
static uint32_t s_pool_index = 0;

static collection_stats_t s_stats = {0};
static nvs_handle_t s_nvs_handle = 0;

// Auto-save tracking
#define AUTO_SAVE_INTERVAL 10  // Save every 10 new catches
static uint32_t s_catches_since_save = 0;
static bool s_needs_save = false;  // Deferred save flag - checked by main loop

// Simple hash function for 8-byte fingerprint to bucket index
static uint8_t hash_to_bucket(const uint8_t hash[8])
{
    uint8_t bucket = 0;
    for (int i = 0; i < 8; i++) {
        bucket ^= hash[i];
    }
    return bucket;
}

// Check if manufacturer is a major one
static bool is_major_manufacturer(uint16_t mfr_id) {
    // Apple, Microsoft, Google, Samsung are major
    return (mfr_id == 0x004C || mfr_id == 0x0006 ||
            mfr_id == 0x00E0 || mfr_id == 0x0075);
}

// Calculate rarity based on categorical criteria
static uint8_t calculate_rarity(const device_fingerprint_t *fp)
{
    bool has_name = fp->features.device_name[0] != '\0';
    bool high_confidence = fp->confidence >= 70;
    bool uncommon_mfr = !is_major_manufacturer(fp->features.manufacturer_id);
    bool has_custom_uuid = fp->features.service_uuids_128_count > 0;

    // Legendary: All features combined
    if (has_name && high_confidence && uncommon_mfr && has_custom_uuid)
        return 5;
    // Epic: Uncommon manufacturer AND custom 128-bit UUIDs
    if (uncommon_mfr && has_custom_uuid)
        return 4;
    // Rare: Good confidence AND (uncommon manufacturer OR custom UUIDs)
    if (high_confidence && (uncommon_mfr || has_custom_uuid))
        return 3;
    // Uncommon: Has device name
    if (has_name)
        return 2;
    // Common: Default
    return 1;
}

// Generate a fun name for unnamed devices
static void generate_creature_name(const uint8_t hash[8], char *name, size_t name_len)
{
    static const char *prefixes[] = {
        "Byte", "Bit", "Ping", "Sig", "Freq", "Wave", "Pulse", "Spark",
        "Flux", "Node", "Link", "Sync", "Beam", "Echo", "Blip", "Zap"
    };
    static const char *suffixes[] = {
        "mon", "bit", "wave", "pulse", "node", "link", "spark", "byte",
        "flux", "beam", "ping", "zap", "volt", "amp", "ohm", "watt"
    };

    int prefix_idx = hash[0] % 16;
    int suffix_idx = hash[1] % 16;
    int number = ((hash[2] << 8) | hash[3]) % 1000;

    snprintf(name, name_len, "%s%s-%03d", prefixes[prefix_idx], suffixes[suffix_idx], number);
}

esp_err_t creature_storage_init(void)
{
    ESP_LOGI(TAG, "Initializing creature storage...");

    // Initialize NVS for stats persistence
    esp_err_t ret = nvs_open("creatures", NVS_READWRITE, &s_nvs_handle);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to open NVS: %s", esp_err_to_name(ret));
    }

    // Clear hash table
    memset(s_hash_table, 0, sizeof(s_hash_table));
    memset(s_creature_pool, 0, sizeof(s_creature_pool));
    s_pool_index = 0;

    // Initialize stats
    s_stats.session_start = esp_timer_get_time();

    // Try to load from storage (SD card or SPIFFS)
    if (storage_is_available()) {
        esp_err_t load_ret = creature_storage_load();
        if (load_ret == ESP_OK) {
            ESP_LOGI(TAG, "Loaded %" PRIu32 " creatures from %s", s_stats.total_creatures,
                     storage_get_type() == STORAGE_SDCARD ? "SD card" : "internal flash");
        } else {
            ESP_LOGI(TAG, "No saved collection found");
        }
    } else {
        ESP_LOGW(TAG, "No storage available, starting with empty collection");
    }

    // Store the count at session start (after loading from storage)
    s_stats.session_start_count = s_stats.total_creatures;
    s_stats.session_new_creatures = 0;

    s_catches_since_save = 0;
    ESP_LOGI(TAG, "Creature storage initialized with %" PRIu32 " existing creatures", s_stats.session_start_count);
    return ESP_OK;
}

esp_err_t creature_storage_add(const device_fingerprint_t *fp)
{
    if (!fp) return ESP_ERR_INVALID_ARG;

    // Check if already exists
    if (creature_storage_exists(fp->hash)) {
        creature_storage_update_sighting(fp->hash, fp->features.rssi_avg);
        return ESP_ERR_INVALID_STATE;
    }

    // DEBUG: Limit creature count for testing
#if DEBUG_MAX_CREATURES > 0
    if (s_stats.total_creatures >= DEBUG_MAX_CREATURES) {
        // Silently ignore new creatures when at limit
        return ESP_ERR_NO_MEM;
    }
#endif

    // Check pool space
    if (s_pool_index >= MAX_CREATURES) {
        ESP_LOGW(TAG, "Creature pool full!");
        return ESP_ERR_NO_MEM;
    }

    // Allocate from pool
    creature_node_t *node = &s_creature_pool[s_pool_index++];

    // Fill in record
    creature_record_t *rec = &node->record;
    memcpy(rec->hash, fp->hash, 8);

    if (fp->features.device_name[0]) {
        strncpy(rec->name, fp->features.device_name, sizeof(rec->name) - 1);
    } else {
        generate_creature_name(fp->hash, rec->name, sizeof(rec->name));
    }

    strncpy(rec->type, fingerprint_get_device_type(fp), sizeof(rec->type) - 1);
    strncpy(rec->manufacturer, fingerprint_get_manufacturer(fp), sizeof(rec->manufacturer) - 1);

    rec->appearance = fp->features.appearance;
    rec->manufacturer_id = fp->features.manufacturer_id;
    rec->first_seen = esp_timer_get_time();
    rec->last_seen = rec->first_seen;
    rec->rssi_best = fp->features.rssi_avg;
    rec->sightings = 1;
    rec->confidence = fp->confidence;
    rec->rarity = calculate_rarity(fp);

    // Add to hash table
    uint8_t bucket = hash_to_bucket(fp->hash);
    node->next = s_hash_table[bucket];
    s_hash_table[bucket] = node;

    // Update stats
    s_stats.total_creatures++;
    s_stats.total_sightings++;
    if (rec->rarity >= 1 && rec->rarity <= 5) {
        s_stats.rarity_counts[rec->rarity - 1]++;
    }

    ESP_LOGI(TAG, "Caught: %s (%s) - Rarity: %d", rec->name, rec->type, rec->rarity);

    // Push to catch queue for UI notification
    esp_err_t queue_err = catch_queue_push(fp);
    if (queue_err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to add to catch queue: %s", esp_err_to_name(queue_err));
    }

    // Auto-save disabled - cJSON_Print + fopen causes heap exhaustion
    // TODO: Implement streaming JSON writer or reduce memory usage
    s_catches_since_save++;
    (void)s_catches_since_save;  // Suppress unused warning

    return ESP_OK;
}

bool creature_storage_exists(const uint8_t hash[8])
{
    uint8_t bucket = hash_to_bucket(hash);
    creature_node_t *node = s_hash_table[bucket];

    while (node) {
        if (memcmp(node->record.hash, hash, 8) == 0) {
            return true;
        }
        node = node->next;
    }

    return false;
}

esp_err_t creature_storage_get(const uint8_t hash[8], creature_record_t *record)
{
    if (!record) return ESP_ERR_INVALID_ARG;

    uint8_t bucket = hash_to_bucket(hash);
    creature_node_t *node = s_hash_table[bucket];

    while (node) {
        if (memcmp(node->record.hash, hash, 8) == 0) {
            memcpy(record, &node->record, sizeof(creature_record_t));
            return ESP_OK;
        }
        node = node->next;
    }

    return ESP_ERR_NOT_FOUND;
}

uint32_t creature_storage_get_index(const uint8_t hash[8])
{
    // Find the creature's position in the pool (1-based index)
    for (uint32_t i = 0; i < s_pool_index; i++) {
        if (memcmp(s_creature_pool[i].record.hash, hash, 8) == 0) {
            return i + 1; // Return 1-based index
        }
    }
    return 0; // Not found
}

esp_err_t creature_storage_update_sighting(const uint8_t hash[8], int8_t rssi)
{
    uint8_t bucket = hash_to_bucket(hash);
    creature_node_t *node = s_hash_table[bucket];

    while (node) {
        if (memcmp(node->record.hash, hash, 8) == 0) {
            node->record.last_seen = esp_timer_get_time();
            node->record.sightings++;
            if (rssi > node->record.rssi_best) {
                node->record.rssi_best = rssi;
            }
            s_stats.total_sightings++;
            return ESP_OK;
        }
        node = node->next;
    }

    return ESP_ERR_NOT_FOUND;
}

uint32_t creature_storage_count(void)
{
    return s_stats.total_creatures;
}

void creature_storage_get_stats(collection_stats_t *stats)
{
    if (stats) {
        memcpy(stats, &s_stats, sizeof(collection_stats_t));
        // Calculate session new creatures
        stats->session_new_creatures = stats->total_creatures - stats->session_start_count;
    }
}

void creature_storage_iterate(creature_iterator_t callback, void *ctx)
{
    if (!callback) return;

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        creature_node_t *node = s_hash_table[i];
        while (node) {
            if (!callback(&node->record, ctx)) {
                return;  // Callback requested stop
            }
            node = node->next;
        }
    }
}

// Helper for sorting
typedef struct {
    creature_record_t *records;
    uint32_t count;
    uint32_t max;
    uint32_t offset;
    uint32_t skipped;
    creature_sort_t sort;
} page_context_t;

static bool collect_callback(const creature_record_t *record, void *ctx)
{
    page_context_t *pc = (page_context_t *)ctx;

    // Skip for offset
    if (pc->skipped < pc->offset) {
        pc->skipped++;
        return true;
    }

    // Check if full
    if (pc->count >= pc->max) {
        return false;
    }

    memcpy(&pc->records[pc->count], record, sizeof(creature_record_t));
    pc->count++;
    return true;
}

uint32_t creature_storage_get_page(creature_record_t *records, uint32_t max_count,
                                   uint32_t offset, creature_sort_t sort)
{
    page_context_t ctx = {
        .records = records,
        .count = 0,
        .max = max_count,
        .offset = offset,
        .skipped = 0,
        .sort = sort
    };

    creature_storage_iterate(collect_callback, &ctx);

    // Simple bubble sort for small pages (would use qsort for larger sets)
    // Guard against underflow when ctx.count is 0 or 1
    if (ctx.count > 1) {
        for (uint32_t i = 0; i < ctx.count - 1; i++) {
            for (uint32_t j = 0; j < ctx.count - i - 1; j++) {
            bool swap = false;
            switch (sort) {
                case SORT_RECENT:
                    swap = records[j].last_seen < records[j + 1].last_seen;
                    break;
                case SORT_RARITY:
                    swap = records[j].rarity < records[j + 1].rarity;
                    break;
                case SORT_SIGHTINGS:
                    swap = records[j].sightings < records[j + 1].sightings;
                    break;
                case SORT_NAME:
                    swap = strcmp(records[j].name, records[j + 1].name) > 0;
                    break;
            }
            if (swap) {
                creature_record_t tmp = records[j];
                records[j] = records[j + 1];
                records[j + 1] = tmp;
            }
            }
        }
    }

    return ctx.count;
}

esp_err_t creature_storage_save(void)
{
    if (!storage_is_available()) {
        ESP_LOGW(TAG, "No storage available, cannot save");
        return ESP_ERR_INVALID_STATE;
    }

    const char *filepath = storage_get_creatures_path();
    if (!filepath) {
        ESP_LOGE(TAG, "Failed to get creatures path");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Saving %" PRIu32 " creatures to %s", s_stats.total_creatures, filepath);

    // Create JSON array
    cJSON *root = cJSON_CreateArray();
    if (!root) {
        ESP_LOGE(TAG, "Failed to create JSON array");
        return ESP_ERR_NO_MEM;
    }

    // Iterate through all creatures and add to JSON
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        creature_node_t *node = s_hash_table[i];
        while (node) {
            creature_record_t *rec = &node->record;

            cJSON *item = cJSON_CreateObject();
            if (item) {
                // Convert hash to hex string
                char hash_str[17];
                snprintf(hash_str, sizeof(hash_str), "%02x%02x%02x%02x%02x%02x%02x%02x",
                         rec->hash[0], rec->hash[1], rec->hash[2], rec->hash[3],
                         rec->hash[4], rec->hash[5], rec->hash[6], rec->hash[7]);

                cJSON_AddStringToObject(item, "hash", hash_str);
                cJSON_AddStringToObject(item, "name", rec->name);
                cJSON_AddStringToObject(item, "type", rec->type);
                cJSON_AddStringToObject(item, "manufacturer", rec->manufacturer);
                cJSON_AddNumberToObject(item, "appearance", rec->appearance);
                cJSON_AddNumberToObject(item, "manufacturer_id", rec->manufacturer_id);
                cJSON_AddNumberToObject(item, "first_seen", (double)rec->first_seen);
                cJSON_AddNumberToObject(item, "last_seen", (double)rec->last_seen);
                cJSON_AddNumberToObject(item, "rssi_best", rec->rssi_best);
                cJSON_AddNumberToObject(item, "sightings", rec->sightings);
                cJSON_AddNumberToObject(item, "confidence", rec->confidence);
                cJSON_AddNumberToObject(item, "rarity", rec->rarity);

                cJSON_AddItemToArray(root, item);
            }

            node = node->next;
        }
    }

    // Convert to string and write to file
    char *json_str = cJSON_Print(root);
    if (!json_str) {
        ESP_LOGE(TAG, "Failed to serialize JSON");
        cJSON_Delete(root);
        return ESP_ERR_NO_MEM;
    }

    FILE *f = fopen(filepath, "w");
    if (!f) {
        ESP_LOGE(TAG, "Failed to open file for writing: %s", filepath);
        cJSON_free(json_str);
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    size_t written = fwrite(json_str, 1, strlen(json_str), f);
    fclose(f);

    cJSON_free(json_str);
    cJSON_Delete(root);

    if (written == strlen(json_str)) {
        ESP_LOGI(TAG, "Successfully saved %" PRIu32 " creatures", s_stats.total_creatures);

        // Also save count to NVS as backup
        if (s_nvs_handle) {
            nvs_set_u32(s_nvs_handle, "count", s_stats.total_creatures);
            nvs_commit(s_nvs_handle);
        }

        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "Failed to write complete file");
        return ESP_FAIL;
    }
}

esp_err_t creature_storage_load(void)
{
    if (!storage_is_available()) {
        return ESP_ERR_INVALID_STATE;
    }

    const char *filepath = storage_get_creatures_path();
    if (!filepath) {
        return ESP_ERR_INVALID_STATE;
    }

    // Check if file exists
    struct stat st;
    if (stat(filepath, &st) != 0) {
        ESP_LOGI(TAG, "No creatures.json file found");
        return ESP_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "Loading creatures from %s (size: %ld bytes)", filepath, st.st_size);

    // Read file
    FILE *f = fopen(filepath, "r");
    if (!f) {
        ESP_LOGE(TAG, "Failed to open file for reading: %s", filepath);
        return ESP_FAIL;
    }

    // Allocate buffer for file contents
    char *json_str = malloc(st.st_size + 1);
    if (!json_str) {
        ESP_LOGE(TAG, "Failed to allocate memory for JSON");
        fclose(f);
        return ESP_ERR_NO_MEM;
    }

    size_t read = fread(json_str, 1, st.st_size, f);
    fclose(f);
    json_str[read] = '\0';

    // Parse JSON
    cJSON *root = cJSON_Parse(json_str);
    free(json_str);

    if (!root) {
        ESP_LOGE(TAG, "Failed to parse JSON");
        return ESP_FAIL;
    }

    if (!cJSON_IsArray(root)) {
        ESP_LOGE(TAG, "JSON root is not an array");
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    // Clear existing data
    memset(s_hash_table, 0, sizeof(s_hash_table));
    memset(s_creature_pool, 0, sizeof(s_creature_pool));
    s_pool_index = 0;
    memset(&s_stats, 0, sizeof(s_stats));
    s_stats.session_start = esp_timer_get_time();

    // Load each creature
    uint32_t loaded = 0;
    cJSON *item = NULL;
    cJSON_ArrayForEach(item, root) {
        if (s_pool_index >= MAX_CREATURES) {
            ESP_LOGW(TAG, "Creature pool full, stopping load");
            break;
        }

        // DEBUG: Limit creature count for testing
#if DEBUG_MAX_CREATURES > 0
        if (loaded >= DEBUG_MAX_CREATURES) {
            ESP_LOGW(TAG, "DEBUG: Limiting to %d creatures", DEBUG_MAX_CREATURES);
            break;
        }
#endif

        creature_node_t *node = &s_creature_pool[s_pool_index++];
        creature_record_t *rec = &node->record;

        // Parse hash from hex string
        cJSON *hash_json = cJSON_GetObjectItem(item, "hash");
        if (cJSON_IsString(hash_json)) {
            const char *hash_str = hash_json->valuestring;
            for (int i = 0; i < 8; i++) {
                sscanf(&hash_str[i * 2], "%2hhx", &rec->hash[i]);
            }
        }

        // Parse strings
        cJSON *name = cJSON_GetObjectItem(item, "name");
        if (cJSON_IsString(name)) {
            strncpy(rec->name, name->valuestring, sizeof(rec->name) - 1);
        }

        cJSON *type = cJSON_GetObjectItem(item, "type");
        if (cJSON_IsString(type)) {
            strncpy(rec->type, type->valuestring, sizeof(rec->type) - 1);
        }

        cJSON *manufacturer = cJSON_GetObjectItem(item, "manufacturer");
        if (cJSON_IsString(manufacturer)) {
            strncpy(rec->manufacturer, manufacturer->valuestring, sizeof(rec->manufacturer) - 1);
        }

        // Parse numbers
        cJSON *appearance = cJSON_GetObjectItem(item, "appearance");
        if (cJSON_IsNumber(appearance)) {
            rec->appearance = appearance->valueint;
        }

        cJSON *manufacturer_id = cJSON_GetObjectItem(item, "manufacturer_id");
        if (cJSON_IsNumber(manufacturer_id)) {
            rec->manufacturer_id = manufacturer_id->valueint;
        }

        cJSON *first_seen = cJSON_GetObjectItem(item, "first_seen");
        if (cJSON_IsNumber(first_seen)) {
            rec->first_seen = (int64_t)first_seen->valuedouble;
        }

        cJSON *last_seen = cJSON_GetObjectItem(item, "last_seen");
        if (cJSON_IsNumber(last_seen)) {
            rec->last_seen = (int64_t)last_seen->valuedouble;
        }

        cJSON *rssi_best = cJSON_GetObjectItem(item, "rssi_best");
        if (cJSON_IsNumber(rssi_best)) {
            rec->rssi_best = rssi_best->valueint;
        }

        cJSON *sightings = cJSON_GetObjectItem(item, "sightings");
        if (cJSON_IsNumber(sightings)) {
            rec->sightings = sightings->valueint;
        }

        cJSON *confidence = cJSON_GetObjectItem(item, "confidence");
        if (cJSON_IsNumber(confidence)) {
            rec->confidence = confidence->valueint;
        }

        cJSON *rarity = cJSON_GetObjectItem(item, "rarity");
        if (cJSON_IsNumber(rarity)) {
            rec->rarity = rarity->valueint;
        }

        // Add to hash table
        uint8_t bucket = hash_to_bucket(rec->hash);
        node->next = s_hash_table[bucket];
        s_hash_table[bucket] = node;

        // Update stats
        s_stats.total_creatures++;
        s_stats.total_sightings += rec->sightings;
        if (rec->rarity >= 1 && rec->rarity <= 5) {
            s_stats.rarity_counts[rec->rarity - 1]++;
        }

        loaded++;
    }

    cJSON_Delete(root);

    ESP_LOGI(TAG, "Loaded %" PRIu32 " creatures from SD card", loaded);
    return ESP_OK;
}

esp_err_t creature_storage_clear(void)
{
    ESP_LOGW(TAG, "Clearing all creatures...");

    // Clear in-memory data
    memset(s_hash_table, 0, sizeof(s_hash_table));
    memset(s_creature_pool, 0, sizeof(s_creature_pool));
    s_pool_index = 0;

    // Reset stats
    memset(&s_stats, 0, sizeof(s_stats));
    s_stats.session_start = esp_timer_get_time();

    // Reset save counter
    s_catches_since_save = 0;

    // Delete saved file if storage is available
    if (storage_is_available()) {
        const char *filepath = storage_get_creatures_path();
        if (filepath) {
            if (remove(filepath) == 0) {
                ESP_LOGI(TAG, "Deleted %s", filepath);
            } else {
                ESP_LOGW(TAG, "Could not delete %s (may not exist)", filepath);
            }
        }
    }

    // Clear NVS count
    if (s_nvs_handle) {
        nvs_erase_key(s_nvs_handle, "count");
        nvs_commit(s_nvs_handle);
    }

    ESP_LOGI(TAG, "All creatures cleared!");
    return ESP_OK;
}

bool creature_storage_needs_save(void)
{
    return s_needs_save;
}

esp_err_t creature_storage_do_deferred_save(void)
{
    if (!s_needs_save) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Performing deferred save...");
    esp_err_t ret = creature_storage_save();
    if (ret == ESP_OK) {
        s_needs_save = false;
    }
    return ret;
}
