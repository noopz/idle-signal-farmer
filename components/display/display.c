/**
 * Display Implementation
 *
 * ST7789 LCD driver with LVGL graphics library.
 */

#include "display.h"
#include "touch.h"
#include "screens.h"
#include "hardware_config.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "lvgl.h"

static const char *TAG = "display";

static esp_lcd_panel_handle_t s_panel_handle = NULL;
static lv_display_t *s_lv_display = NULL;
static SemaphoreHandle_t s_lvgl_mux = NULL;

/* LVGL display buffers - allocated in PSRAM */
#define LVGL_BUFFER_HEIGHT 40  /* Number of lines to buffer */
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
 * LVGL mutex lock callback
 */
static void lvgl_lock(void)
{
    xSemaphoreTakeRecursive(s_lvgl_mux, portMAX_DELAY);
}

/**
 * LVGL mutex unlock callback
 */
static void lvgl_unlock(void)
{
    xSemaphoreGiveRecursive(s_lvgl_mux);
}

/**
 * LVGL flush callback - sends buffer to ST7789
 */
static void lvgl_flush_cb(lv_display_t *display, const lv_area_t *area, uint8_t *px_map)
{
    int x1 = area->x1;
    int y1 = area->y1;
    int x2 = area->x2;
    int y2 = area->y2;

    /* Send the pixel data to the LCD */
    esp_lcd_panel_draw_bitmap(s_panel_handle, x1, y1, x2 + 1, y2 + 1, px_map);

    /* Inform LVGL that flushing is complete */
    lv_display_flush_ready(display);
}


/**
 * Initialize touch controller (CST328)
 */
static esp_err_t touch_init(void)
{
    // Initialize I2C for touch
    i2c_config_t i2c_cfg = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = TOUCH_SDA_PIN,
        .scl_io_num = TOUCH_SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400000,
    };
    esp_err_t ret = i2c_param_config(TOUCH_I2C_NUM, &i2c_cfg);
    if (ret != ESP_OK) return ret;

    ret = i2c_driver_install(TOUCH_I2C_NUM, I2C_MODE_MASTER, 0, 0, 0);
    if (ret != ESP_OK) return ret;

    // Reset touch controller
    gpio_config_t rst_cfg = {
        .pin_bit_mask = (1ULL << TOUCH_RST_PIN),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&rst_cfg);
    gpio_set_level(TOUCH_RST_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(TOUCH_RST_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(50));

    ESP_LOGI(TAG, "Touch controller initialized");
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

    // Create LCD panel IO
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .dc_gpio_num = LCD_DC_PIN,
        .cs_gpio_num = LCD_CS_PIN,
        .pclk_hz = LCD_PIXEL_CLK,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_cfg, &io_handle));

    // Create LCD panel (ST7789)
    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = LCD_RST_PIN,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_cfg, &s_panel_handle));

    // Initialize panel
    ESP_ERROR_CHECK(esp_lcd_panel_reset(s_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(s_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(s_panel_handle, true));  // ST7789 needs color inversion
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(s_panel_handle, false));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(s_panel_handle, false, false));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(s_panel_handle, true));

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

    // Allocate draw buffers in PSRAM (2 buffers for double buffering)
    size_t buf_size = LCD_WIDTH * LVGL_BUFFER_HEIGHT * sizeof(lv_color_t);
    s_draw_buf1 = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    s_draw_buf2 = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    if (!s_draw_buf1 || !s_draw_buf2) {
        ESP_LOGE(TAG, "Failed to allocate LVGL draw buffers");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "LVGL draw buffers allocated: %d bytes each", buf_size);

    // Create LVGL display
    s_lv_display = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    if (!s_lv_display) {
        ESP_LOGE(TAG, "Failed to create LVGL display");
        return ESP_ERR_NO_MEM;
    }

    // Set display buffers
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

    lvgl_lock();
    esp_err_t nav_ret = nav_init();
    lvgl_unlock();

    if (nav_ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize navigation system");
        return nav_ret;
    }

    ESP_LOGI(TAG, "Display initialized: %dx%d", LCD_WIDTH, LCD_HEIGHT);
    return ESP_OK;
}

void display_show_splash(void)
{
    ESP_LOGI(TAG, "Showing splash screen");
    lvgl_lock();
    nav_goto(SCREEN_SPLASH, NULL);
    lvgl_unlock();
}

void display_show_collection(void)
{
    ESP_LOGI(TAG, "Showing collection screen");
    lvgl_lock();
    nav_goto(SCREEN_LIST, NULL);
    lvgl_unlock();
}

void display_show_creature_detail(const uint8_t hash[8])
{
    ESP_LOGI(TAG, "Showing creature detail");
    lvgl_lock();
    // Pass hash as data pointer (in real implementation, would copy to persistent storage)
    nav_goto(SCREEN_DETAIL, (void *)hash);
    lvgl_unlock();
}

void display_show_catch_animation(const char *name, uint8_t rarity)
{
    ESP_LOGI(TAG, "Showing catch animation for: %s (rarity %d)", name, rarity);
    lvgl_lock();
    nav_show_catch_overlay(name, rarity);
    lvgl_unlock();
}

void display_show_stats(void)
{
    ESP_LOGI(TAG, "Showing stats screen");
    lvgl_lock();
    nav_goto(SCREEN_STATS, NULL);
    lvgl_unlock();
}

void display_update(void)
{
    /* Call LVGL timer handler - this must be called periodically */
    lvgl_lock();
    lv_timer_handler();
    lvgl_unlock();
}

void display_check_catch_queue(void)
{
    /* Check catch queue with proper locking */
    lvgl_lock();
    nav_check_catch_queue();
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
