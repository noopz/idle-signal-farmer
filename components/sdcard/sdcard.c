/**
 * Storage Implementation
 *
 * Smart storage with SD card priority and SPIFFS fallback.
 * Automatically migrates data when SD card becomes available.
 */

#include "sdcard.h"

#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <dirent.h>
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "esp_spiffs.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"

// SD Card pins (from hardware_config.h)
#define SD_HOST         SPI3_HOST
#define SD_MISO_PIN     16
#define SD_MOSI_PIN     17
#define SD_SCLK_PIN     14
#define SD_CS_PIN       21

static const char *TAG = "storage";

// Mount points
static const char *SDCARD_MOUNT = "/sdcard";
static const char *SPIFFS_MOUNT = "/spiffs";
static const char *CREATURES_FILE = "/creatures.json";

// State
static storage_type_t s_storage_type = STORAGE_NONE;
static bool s_sdcard_mounted = false;
static bool s_spiffs_mounted = false;
static sdmmc_card_t *s_card = NULL;
static bool s_spi_bus_initialized = false;

// Path buffers
static char s_creatures_path[64] = {0};

/**
 * Initialize SPIFFS (internal flash storage)
 */
static esp_err_t init_spiffs(void)
{
    ESP_LOGI(TAG, "Initializing SPIFFS...");

    esp_vfs_spiffs_conf_t conf = {
        .base_path = SPIFFS_MOUNT,
        .partition_label = "storage",
        .max_files = 5,
        .format_if_mount_failed = true  // Format if needed
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount or format SPIFFS");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "SPIFFS partition not found");
        } else {
            ESP_LOGE(TAG, "Failed to initialize SPIFFS (%s)", esp_err_to_name(ret));
        }
        return ret;
    }

    // Get SPIFFS info
    size_t total = 0, used = 0;
    ret = esp_spiffs_info("storage", &total, &used);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "SPIFFS: %d KB total, %d KB used", total / 1024, used / 1024);
    }

    s_spiffs_mounted = true;
    return ESP_OK;
}

/**
 * Initialize SPI bus for SD card
 */
static esp_err_t init_spi_bus(void)
{
    if (s_spi_bus_initialized) {
        return ESP_OK;
    }

    spi_bus_config_t bus_cfg = {
        .mosi_io_num = SD_MOSI_PIN,
        .miso_io_num = SD_MISO_PIN,
        .sclk_io_num = SD_SCLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };

    esp_err_t ret = spi_bus_initialize(SD_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "SPI bus init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    s_spi_bus_initialized = true;
    return ESP_OK;
}

/**
 * Try to mount SD card
 */
static esp_err_t try_mount_sdcard(void)
{
    if (s_sdcard_mounted) {
        return ESP_OK;
    }

    // Initialize SPI bus if needed
    esp_err_t ret = init_spi_bus();
    if (ret != ESP_OK) {
        return ret;
    }

    ESP_LOGI(TAG, "Trying to mount SD card...");

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = SD_CS_PIN;
    slot_config.host_id = SD_HOST;

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SD_HOST;

    ret = esp_vfs_fat_sdspi_mount(SDCARD_MOUNT, &host, &slot_config, &mount_config, &s_card);

    if (ret != ESP_OK) {
        ESP_LOGD(TAG, "SD card not available: %s", esp_err_to_name(ret));
        return ret;
    }

    s_sdcard_mounted = true;
    sdmmc_card_print_info(stdout, s_card);
    ESP_LOGI(TAG, "SD card mounted at %s", SDCARD_MOUNT);

    return ESP_OK;
}

/**
 * Copy a file from src to dst
 */
static esp_err_t copy_file(const char *src, const char *dst)
{
    FILE *fsrc = fopen(src, "r");
    if (!fsrc) {
        ESP_LOGW(TAG, "Cannot open source file: %s", src);
        return ESP_ERR_NOT_FOUND;
    }

    FILE *fdst = fopen(dst, "w");
    if (!fdst) {
        fclose(fsrc);
        ESP_LOGE(TAG, "Cannot create destination file: %s", dst);
        return ESP_FAIL;
    }

    char buf[512];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fsrc)) > 0) {
        if (fwrite(buf, 1, n, fdst) != n) {
            ESP_LOGE(TAG, "Write error during copy");
            fclose(fsrc);
            fclose(fdst);
            return ESP_FAIL;
        }
    }

    fclose(fsrc);
    fclose(fdst);

    ESP_LOGI(TAG, "Copied %s -> %s", src, dst);
    return ESP_OK;
}

/**
 * Migrate data from SPIFFS to SD card
 */
static esp_err_t migrate_to_sdcard(void)
{
    ESP_LOGI(TAG, "Migrating data from SPIFFS to SD card...");

    char spiffs_creatures[64];
    char sdcard_creatures[64];
    snprintf(spiffs_creatures, sizeof(spiffs_creatures), "%s%s", SPIFFS_MOUNT, CREATURES_FILE);
    snprintf(sdcard_creatures, sizeof(sdcard_creatures), "%s%s", SDCARD_MOUNT, CREATURES_FILE);

    // Check if SPIFFS has creatures.json
    struct stat st;
    if (stat(spiffs_creatures, &st) != 0) {
        ESP_LOGI(TAG, "No creatures.json in SPIFFS, nothing to migrate");
        return ESP_OK;
    }

    // Check if SD card already has creatures.json
    if (stat(sdcard_creatures, &st) == 0) {
        ESP_LOGW(TAG, "SD card already has creatures.json, skipping migration to avoid data loss");
        // Still delete SPIFFS version to switch storage
        // Actually, let's be safe and NOT delete if SD already has data
        return ESP_OK;
    }

    // Copy creatures.json to SD card
    esp_err_t ret = copy_file(spiffs_creatures, sdcard_creatures);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Migration failed!");
        return ret;
    }

    // Delete from SPIFFS
    if (remove(spiffs_creatures) == 0) {
        ESP_LOGI(TAG, "Removed %s from SPIFFS", CREATURES_FILE);
    } else {
        ESP_LOGW(TAG, "Failed to remove SPIFFS file (non-critical)");
    }

    ESP_LOGI(TAG, "Migration complete!");
    return ESP_OK;
}

/**
 * Update the creatures path based on current storage
 */
static void update_creatures_path(void)
{
    const char *base = storage_get_path();
    if (base) {
        snprintf(s_creatures_path, sizeof(s_creatures_path), "%s%s", base, CREATURES_FILE);
    } else {
        s_creatures_path[0] = '\0';
    }
}

esp_err_t storage_init(void)
{
    ESP_LOGI(TAG, "Initializing storage system...");

    // Try SD card first
    esp_err_t ret = try_mount_sdcard();
    if (ret == ESP_OK) {
        s_storage_type = STORAGE_SDCARD;
        ESP_LOGI(TAG, "Using SD card for storage");
    } else {
        // Fall back to SPIFFS
        ret = init_spiffs();
        if (ret == ESP_OK) {
            s_storage_type = STORAGE_SPIFFS;
            ESP_LOGI(TAG, "Using internal flash (SPIFFS) for storage");
        } else {
            s_storage_type = STORAGE_NONE;
            ESP_LOGE(TAG, "No storage available!");
            return ESP_FAIL;
        }
    }

    update_creatures_path();
    ESP_LOGI(TAG, "Creatures will be stored at: %s", s_creatures_path);

    return ESP_OK;
}

storage_type_t storage_get_type(void)
{
    return s_storage_type;
}

bool storage_is_available(void)
{
    return s_storage_type != STORAGE_NONE;
}

const char* storage_get_path(void)
{
    switch (s_storage_type) {
        case STORAGE_SDCARD:
            return SDCARD_MOUNT;
        case STORAGE_SPIFFS:
            return SPIFFS_MOUNT;
        default:
            return NULL;
    }
}

const char* storage_get_creatures_path(void)
{
    if (s_creatures_path[0] == '\0') {
        return NULL;
    }
    return s_creatures_path;
}

bool storage_check_and_migrate(void)
{
    // Only check if we're currently on SPIFFS
    if (s_storage_type != STORAGE_SPIFFS) {
        return false;
    }

    // Try to mount SD card
    if (try_mount_sdcard() != ESP_OK) {
        return false;
    }

    ESP_LOGI(TAG, "SD card detected! Migrating from SPIFFS...");

    // Migrate data
    esp_err_t ret = migrate_to_sdcard();
    if (ret == ESP_OK) {
        // Switch to SD card storage
        s_storage_type = STORAGE_SDCARD;
        update_creatures_path();
        ESP_LOGI(TAG, "Now using SD card for storage");
        return true;
    }

    return false;
}

esp_err_t storage_try_mount_sdcard(void)
{
    return try_mount_sdcard();
}

esp_err_t storage_unmount(void)
{
    esp_err_t ret = ESP_OK;

    if (s_sdcard_mounted) {
        ESP_LOGI(TAG, "Unmounting SD card...");
        ret = esp_vfs_fat_sdcard_unmount(SDCARD_MOUNT, s_card);
        s_sdcard_mounted = false;
        s_card = NULL;
    }

    if (s_spiffs_mounted) {
        ESP_LOGI(TAG, "Unmounting SPIFFS...");
        ret = esp_vfs_spiffs_unregister("storage");
        s_spiffs_mounted = false;
    }

    if (s_spi_bus_initialized) {
        spi_bus_free(SD_HOST);
        s_spi_bus_initialized = false;
    }

    s_storage_type = STORAGE_NONE;
    return ret;
}
