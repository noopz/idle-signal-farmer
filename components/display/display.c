/**
 * Display Implementation
 *
 * ST7789 LCD driver with LVGL graphics library.
 */

#include "display.h"
#include "touch.h"
#include "screens.h"
#include "screenshot.h"
#include "hardware_config.h"
#include "sf_ui.h"
#include "sf_upgrades_ui.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "lvgl.h"

/* LVGL tick period in milliseconds */
#define LVGL_TICK_PERIOD_MS 2

/* LVGL task configuration - runs on Core 1 for SPI/BLE separation */
#define LVGL_TASK_STACK_SIZE 8192
#define LVGL_TASK_PRIORITY 5
#define LVGL_TASK_CORE 1

static const char *TAG = "display";

static esp_lcd_panel_handle_t s_panel_handle = NULL;
static esp_lcd_panel_io_handle_t s_io_handle = NULL;
static lv_display_t *s_lv_display = NULL;
static SemaphoreHandle_t s_lvgl_mux = NULL;
static TaskHandle_t s_lvgl_task_handle = NULL;

/* LVGL display buffers - allocated in PSRAM */
#define LVGL_BUFFER_HEIGHT 20  /* Lines to buffer - reduced from 40 for DMA memory constraints */
static lv_color_t *s_draw_buf1 = NULL;
static lv_color_t *s_draw_buf2 = NULL;

/**
 * Initialize backlight GPIO
 */
static void backlight_init(void)
{
    gpio_config_t bl_cfg = {
        .pin_bit_mask = (1ULL << LCD_BL_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&bl_cfg);
    gpio_set_level(LCD_BL_PIN, 1);  // Turn on backlight
}

/**
 * LVGL mutex lock with timeout
 * Returns true if lock acquired, false if timeout
 *
 * CRITICAL: Do NOT use portMAX_DELAY here!
 * The LVGL task can hold the mutex for extended periods during lv_timer_handler().
 * If the main loop blocks forever waiting, it starves IDLE0 and triggers watchdog.
 *
 * See: https://github.com/lvgl/lvgl/issues/6414
 */
static bool lvgl_lock_timeout(uint32_t timeout_ms)
{
    return xSemaphoreTakeRecursive(s_lvgl_mux, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

/**
 * LVGL mutex lock for initialization (can wait longer)
 */
static void lvgl_lock_init(void)
{
    xSemaphoreTakeRecursive(s_lvgl_mux, portMAX_DELAY);
}

/**
 * LVGL mutex lock for main loop operations (short timeout to prevent watchdog)
 */
static bool lvgl_lock(void)
{
    // 100ms timeout - long enough for most operations, short enough to prevent watchdog
    return lvgl_lock_timeout(100);
}

/**
 * LVGL mutex unlock callback
 */
static void lvgl_unlock(void)
{
    xSemaphoreGiveRecursive(s_lvgl_mux);
}

/**
 * LVGL tick timer callback - called periodically to advance LVGL's internal clock
 * This is CRITICAL for LVGL to know when to redraw!
 */
static void lvgl_tick_cb(void *arg)
{
    lv_tick_inc(LVGL_TICK_PERIOD_MS);
}

/**
 * Dedicated LVGL task - runs on Core 1 to avoid conflicts with BLE on Core 0
 *
 * This is the RECOMMENDED architecture from the official lv_port_esp32:
 * https://github.com/lvgl/lv_port_esp32/blob/master/main/main.c
 *
 * Key benefits:
 * - LVGL runs independently on its own core
 * - BLE stack on Core 0 doesn't compete for CPU time
 * - SPI DMA transactions are more orderly
 * - Mutex ensures thread-safe LVGL access from other tasks
 */
static void lvgl_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "LVGL task started on core %d", xPortGetCoreID());

    while (1) {
        // Take mutex before calling LVGL functions
        if (xSemaphoreTakeRecursive(s_lvgl_mux, pdMS_TO_TICKS(50)) == pdTRUE) {
            // lv_timer_handler returns the time until next scheduled task
            uint32_t delay_ms = lv_timer_handler();
            xSemaphoreGiveRecursive(s_lvgl_mux);

            // Clamp delay to reasonable bounds
            if (delay_ms < 5) delay_ms = 5;
            if (delay_ms > 50) delay_ms = 50;

            vTaskDelay(pdMS_TO_TICKS(delay_ms));
        } else {
            // Couldn't get mutex, wait a bit and try again
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

/**
 * SPI transaction complete callback - called from ISR when DMA transfer finishes
 * This notifies LVGL that the flush is complete so it can proceed with the next buffer.
 */
static bool lcd_trans_done_cb(esp_lcd_panel_io_handle_t panel_io,
                               esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    (void)panel_io;
    (void)edata;
    (void)user_ctx;

    // Notify LVGL that flush is complete (ISR-safe in LVGL 9)
    if (s_lv_display) {
        lv_display_flush_ready(s_lv_display);
    }
    return false;
}

/**
 * LVGL flush callback - sends buffer to ST7789
 * Queues the DMA transaction and returns - ISR callback notifies completion.
 */
static void lvgl_flush_cb(lv_display_t *display, const lv_area_t *area, uint8_t *px_map)
{
    (void)display;

    // Queue the DMA transaction
    esp_err_t ret = esp_lcd_panel_draw_bitmap(s_panel_handle, area->x1, area->y1,
                                               area->x2 + 1, area->y2 + 1, px_map);

    // If SPI fails, we MUST still call flush_ready or LVGL hangs forever
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "SPI flush failed ret=%d", ret);
        lv_display_flush_ready(s_lv_display);
    }
}


/**
 * Hardware reset for touch controller (CST328)
 * Note: I2C initialization is done in touch_driver_init() in touch.c
 */
static esp_err_t touch_init(void)
{
    // Reset touch controller hardware
    gpio_config_t rst_cfg = {
        .pin_bit_mask = (1ULL << TOUCH_RST_PIN),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&rst_cfg);
    gpio_set_level(TOUCH_RST_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(TOUCH_RST_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(50));

    ESP_LOGI(TAG, "Touch controller hardware reset complete");
    return ESP_OK;
}

esp_err_t display_init(void)
{
    ESP_LOGI(TAG, "Initializing display...");

    // Initialize backlight
    backlight_init();

    // Initialize SPI bus
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = LCD_MOSI_PIN,
        .miso_io_num = -1,
        .sclk_io_num = LCD_SCLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_WIDTH * LCD_HEIGHT * 2 + 8,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus_cfg, SPI_DMA_CH_AUTO));

    // Create LCD panel IO with DMA completion callback
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .dc_gpio_num = LCD_DC_PIN,
        .cs_gpio_num = LCD_CS_PIN,
        .pclk_hz = LCD_PIXEL_CLK,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,  // Default queue depth
        .on_color_trans_done = lcd_trans_done_cb,  // Called when DMA completes
        .user_ctx = NULL,  // Will use static s_lv_display
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_cfg, &s_io_handle));

    // Create LCD panel (ST7789)
    // NOTE: Demo uses RGB, not BGR!
    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = LCD_RST_PIN,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,  // RGB (matches demo exactly)
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(s_io_handle, &panel_cfg, &s_panel_handle));

    // Initialize panel
    ESP_ERROR_CHECK(esp_lcd_panel_reset(s_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(s_panel_handle));

    // =========================================================================
    // Vendor-specific ST7789 initialization (from Waveshare Vernon_ST7789T.c)
    // These settings are CRITICAL for proper display quality!
    // Order and values must match demo EXACTLY
    // =========================================================================
    ESP_LOGI(TAG, "Applying ST7789 vendor tuning...");

    // MADCTL (0x36) - Memory Data Access Control - CRITICAL for orientation!
    // Bit 7 (MY): Row Address Order
    // Bit 6 (MX): Column Address Order (horizontal mirror)
    // Bit 5 (MV): Row/Column Exchange
    // 0x40 = MX set = mirror horizontally to fix backwards text
    esp_lcd_panel_io_tx_param(s_io_handle, 0x36, (uint8_t[]){0x40}, 1);

    // RAM Control (0xB0) - Demo sends this first!
    esp_lcd_panel_io_tx_param(s_io_handle, 0xB0, (uint8_t[]){0x00, 0xE8}, 2);

    // Porch Setting (0xB2) - critical for display quality
    esp_lcd_panel_io_tx_param(s_io_handle, 0xB2, (uint8_t[]){0x0c, 0x0c, 0x00, 0x33, 0x33}, 5);

    // Gate Control (0xB7) - VCOM voltage tuning
    esp_lcd_panel_io_tx_param(s_io_handle, 0xB7, (uint8_t[]){0x75}, 1);

    // VCOM Setting (0xBB)
    esp_lcd_panel_io_tx_param(s_io_handle, 0xBB, (uint8_t[]){0x1A}, 1);

    // LCM Control (0xC0)
    esp_lcd_panel_io_tx_param(s_io_handle, 0xC0, (uint8_t[]){0x80}, 1);

    // VDV and VRH Command Enable (0xC2)
    esp_lcd_panel_io_tx_param(s_io_handle, 0xC2, (uint8_t[]){0x01, 0xff}, 2);

    // VRH Set (0xC3)
    esp_lcd_panel_io_tx_param(s_io_handle, 0xC3, (uint8_t[]){0x13}, 1);

    // VDV Set (0xC4)
    esp_lcd_panel_io_tx_param(s_io_handle, 0xC4, (uint8_t[]){0x20}, 1);

    // Frame Rate Control (0xC6) - 60Hz
    esp_lcd_panel_io_tx_param(s_io_handle, 0xC6, (uint8_t[]){0x0F}, 1);

    // Power Control 1 (0xD0)
    esp_lcd_panel_io_tx_param(s_io_handle, 0xD0, (uint8_t[]){0xA4, 0xA1}, 2);

    // Positive Voltage Gamma Control (0xE0) - critical for color quality
    esp_lcd_panel_io_tx_param(s_io_handle, 0xE0, (uint8_t[]){
        0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38, 0x44,
        0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30}, 14);

    // Negative Voltage Gamma Control (0xE1)
    esp_lcd_panel_io_tx_param(s_io_handle, 0xE1, (uint8_t[]){
        0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37, 0x44,
        0x4D, 0x38, 0x15, 0x16, 0x2C, 0x2E}, 14);

    // Color Inversion ON (0x21) - ST7789 specific
    esp_lcd_panel_io_tx_param(s_io_handle, 0x21, NULL, 0);

    // Display ON (0x29)
    esp_lcd_panel_io_tx_param(s_io_handle, 0x29, NULL, 0);

    // Don't call esp_lcd_panel_mirror/swap - we set MADCTL directly above
    ESP_LOGI(TAG, "ST7789 vendor tuning complete");

    // Initialize touch
    touch_init();

    // =========================================================================
    // Initialize LVGL
    // =========================================================================

    ESP_LOGI(TAG, "Initializing LVGL...");

    // Create LVGL mutex for thread safety
    s_lvgl_mux = xSemaphoreCreateRecursiveMutex();
    if (!s_lvgl_mux) {
        ESP_LOGE(TAG, "Failed to create LVGL mutex");
        return ESP_ERR_NO_MEM;
    }

    // Initialize LVGL library
    lv_init();

    // Create LVGL tick timer - CRITICAL: LVGL needs this to know when time passes!
    const esp_timer_create_args_t lvgl_tick_timer_args = {
        .callback = &lvgl_tick_cb,
        .name = "lvgl_tick"
    };
    esp_timer_handle_t lvgl_tick_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, LVGL_TICK_PERIOD_MS * 1000));
    ESP_LOGI(TAG, "LVGL tick timer started (%d ms period)", LVGL_TICK_PERIOD_MS);

    // Allocate draw buffers in INTERNAL DMA-capable RAM (not PSRAM!)
    // CRITICAL: Using PSRAM requires SPI driver to allocate temporary internal buffers
    // during each flush, which fails when BLE is active and internal RAM is fragmented.
    // Using internal DMA memory directly avoids this allocation and fixes ESP_ERR_NO_MEM.
    size_t buf_size = LCD_WIDTH * LVGL_BUFFER_HEIGHT * sizeof(lv_color_t);
    s_draw_buf1 = heap_caps_malloc(buf_size, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    s_draw_buf2 = heap_caps_malloc(buf_size, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);

    if (!s_draw_buf1 || !s_draw_buf2) {
        ESP_LOGE(TAG, "Failed to allocate LVGL draw buffers in internal DMA memory");
        ESP_LOGE(TAG, "Needed: %d bytes each, try reducing LVGL_BUFFER_HEIGHT", buf_size);
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "LVGL draw buffers allocated in internal DMA RAM: %d bytes each", buf_size);

    // Create LVGL display
    s_lv_display = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    if (!s_lv_display) {
        ESP_LOGE(TAG, "Failed to create LVGL display");
        return ESP_ERR_NO_MEM;
    }

    // Set display buffers - using PARTIAL mode with double buffering
    // Full-frame DIRECT mode causes ESP_ERR_NO_MEM (DMA can't handle 153KB transfers)
    lv_display_set_buffers(s_lv_display, s_draw_buf1, s_draw_buf2, buf_size, LV_DISPLAY_RENDER_MODE_PARTIAL);

    // Set flush callback
    lv_display_set_flush_cb(s_lv_display, lvgl_flush_cb);

    // Set LVGL mutex callbacks for thread safety
    lv_display_set_user_data(s_lv_display, s_lvgl_mux);

    ESP_LOGI(TAG, "LVGL initialized successfully");
    ESP_LOGI(TAG, "Display: %dx%d, Buffer: %d lines", LCD_WIDTH, LCD_HEIGHT, LVGL_BUFFER_HEIGHT);

    // =========================================================================
    // Initialize touch input driver
    // =========================================================================

    esp_err_t touch_ret = touch_driver_init();
    if (touch_ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize touch driver: %s", esp_err_to_name(touch_ret));
    }

    // =========================================================================
    // Initialize navigation system
    // =========================================================================

    // Use lvgl_lock_init() during startup (LVGL task not running yet, safe to wait)
    lvgl_lock_init();
    esp_err_t nav_ret = nav_init();
    lvgl_unlock();

    if (nav_ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize navigation system");
        return nav_ret;
    }

    // =========================================================================
    // Initialize Signal Farmer UI screens
    // =========================================================================
    // NOTE: Signal Farmer screens are now created on-demand by the navigation system
    // No pre-initialization needed - screens are transient and created when navigated to

    // Show initial splash screen (nav_init no longer does this)
    // Use lvgl_lock_init() during startup (LVGL task not running yet, safe to wait)
    lvgl_lock_init();
    nav_goto(SCREEN_SPLASH, NULL);
    lvgl_unlock();

    // =========================================================================
    // Create dedicated LVGL task on Core 1
    // This is the RECOMMENDED architecture from lv_port_esp32
    // BLE runs on Core 0, LVGL on Core 1 - no resource conflicts
    // =========================================================================
    BaseType_t task_ret = xTaskCreatePinnedToCore(
        lvgl_task,              // Task function
        "lvgl",                 // Task name
        LVGL_TASK_STACK_SIZE,   // Stack size (8KB)
        NULL,                   // Parameters
        LVGL_TASK_PRIORITY,     // Priority (5)
        &s_lvgl_task_handle,    // Task handle
        LVGL_TASK_CORE          // Core 1
    );

    if (task_ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create LVGL task");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "LVGL task created on Core %d", LVGL_TASK_CORE);
    ESP_LOGI(TAG, "Display initialized: %dx%d", LCD_WIDTH, LCD_HEIGHT);
    return ESP_OK;
}

void display_show_splash(void)
{
    ESP_LOGI(TAG, "Showing splash screen");
    if (!lvgl_lock()) {
        ESP_LOGW(TAG, "Could not acquire LVGL lock for splash screen");
        return;
    }
    nav_goto(SCREEN_SPLASH, NULL);
    lvgl_unlock();
}

void display_show_collection(void)
{
    ESP_LOGI(TAG, "Showing collection screen");
    if (!lvgl_lock()) {
        ESP_LOGW(TAG, "Could not acquire LVGL lock for collection screen");
        return;
    }
    nav_goto(SCREEN_LIST, NULL);
    lvgl_unlock();
}

void display_show_creature_detail(const uint8_t hash[8])
{
    ESP_LOGI(TAG, "Showing creature detail");
    if (!lvgl_lock()) {
        ESP_LOGW(TAG, "Could not acquire LVGL lock for creature detail");
        return;
    }
    // Pass hash as data pointer (in real implementation, would copy to persistent storage)
    nav_goto(SCREEN_DETAIL, (void *)hash);
    lvgl_unlock();
}

void display_show_catch_animation(const char *name, uint8_t rarity)
{
    ESP_LOGI(TAG, "Showing catch animation for: %s (rarity %d)", name, rarity);
    if (!lvgl_lock()) {
        ESP_LOGW(TAG, "Could not acquire LVGL lock for catch animation");
        return;
    }
    nav_show_catch_overlay(name, rarity);
    lvgl_unlock();
}

void display_show_stats(void)
{
    ESP_LOGI(TAG, "Showing stats screen");
    if (!lvgl_lock()) {
        ESP_LOGW(TAG, "Could not acquire LVGL lock for stats screen");
        return;
    }
    nav_goto(SCREEN_STATS, NULL);
    lvgl_unlock();
}

void display_show_sf_main(void)
{
    ESP_LOGI(TAG, "Showing Signal Farmer main screen");
    if (!lvgl_lock()) {
        ESP_LOGW(TAG, "Could not acquire LVGL lock for SF main screen");
        return;
    }
    nav_goto(SCREEN_SF_MAIN, NULL);
    lvgl_unlock();
}

void display_update(void)
{
    /*
     * NO-OP: The dedicated LVGL task now handles lv_timer_handler()
     *
     * This function is kept for API compatibility but does nothing.
     * The LVGL task runs on Core 1 and calls lv_timer_handler() in a loop.
     * This architecture prevents SPI/BLE DMA conflicts.
     *
     * See: https://github.com/lvgl/lv_port_esp32/blob/master/main/main.c
     */
}

void display_check_catch_queue(void)
{
    /* Check catch queue with proper locking.
     * Skip if lock not available - will be called again next loop iteration.
     * This prevents blocking main loop and starving IDLE0 watchdog. */
    if (!lvgl_lock()) {
        return;  // LVGL task busy, try again later
    }
    nav_check_catch_queue();
    lvgl_unlock();
}

void display_sf_update(void)
{
    /* Update Signal Farmer UI with proper locking.
     * Skip if lock not available - will be called again next dirty check.
     * This prevents blocking main loop and starving IDLE0 watchdog. */
    if (!lvgl_lock()) {
        return;  // LVGL task busy, try again later
    }
    sf_ui_update();
    lvgl_unlock();
}

uint16_t display_get_width(void)
{
    return LCD_WIDTH;
}

uint16_t display_get_height(void)
{
    return LCD_HEIGHT;
}

esp_err_t display_screenshot(void)
{
    /* Take screenshot with proper LVGL locking */
    if (!lvgl_lock()) {
        ESP_LOGW(TAG, "Could not acquire LVGL lock for screenshot");
        return ESP_ERR_TIMEOUT;
    }
    esp_err_t ret = screenshot_capture_hex();
    lvgl_unlock();
    return ret;
}
