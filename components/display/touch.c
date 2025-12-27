/**
 * Touch Input Driver Implementation for CST328
 *
 * Reads touch data from CST328 touch controller via I2C and provides
 * LVGL input device integration.
 */

#include "touch.h"
#include "hardware_config.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "lvgl.h"

static const char *TAG = "touch";

// CST328 Touch Controller Registers (16-bit addresses!)
// These are the CORRECT register addresses from the Waveshare demo
#define CST328_READ_NUMBER_REG      0xD005  // Touch point count register
#define CST328_READ_XY_REG          0xD000  // Touch XY data register
#define CST328_DEBUG_INFO_MODE      0xD101  // Enter debug info mode
#define CST328_NORMAL_MODE          0xD109  // Enter normal operation mode
#define CST328_DEBUG_INFO_BOOT_TIME 0xD1FC  // Firmware boot time ID
#define CST328_DEBUG_INFO_RES_X     0xD1F8  // X resolution
#define CST328_DEBUG_INFO_RES_Y     0xD1FA  // Y resolution

#define CST328_MAX_POINTS           5       // Maximum touch points supported

// Touch point structure
typedef struct {
    uint16_t x;
    uint16_t y;
    uint8_t id;
    uint8_t event;  // 0=down, 1=up, 2=contact
} touch_point_t;

// Touch interrupt handling
static volatile bool s_touch_irq_pending = false;

/**
 * Touch interrupt handler
 */
static void IRAM_ATTR touch_isr_handler(void *arg)
{
    s_touch_irq_pending = true;
}

/**
 * Write to CST328 16-bit register address
 */
static esp_err_t cst328_write_reg(uint16_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (TOUCH_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, (reg >> 8) & 0xFF, true);   // High byte of register
    i2c_master_write_byte(cmd, reg & 0xFF, true);          // Low byte of register
    if (data && len > 0) {
        i2c_master_write(cmd, data, len, true);
    }
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(TOUCH_I2C_NUM, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    return ret;
}

/**
 * Read from CST328 16-bit register address
 */
static esp_err_t cst328_read_reg(uint16_t reg, uint8_t *data, size_t len)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (TOUCH_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, (reg >> 8) & 0xFF, true);   // High byte of register
    i2c_master_write_byte(cmd, reg & 0xFF, true);          // Low byte of register
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (TOUCH_I2C_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, data, len, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(TOUCH_I2C_NUM, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    return ret;
}

/**
 * Read touch data from CST328 via I2C
 * Uses 16-bit register addresses as per Waveshare demo (CST328.c)
 *
 * Data format from 0xD000 (demo uses offset +1 from start):
 * Byte 0: finger ID / event info
 * Bytes 1,3: X coordinate (12-bit: byte1 << 4 | byte3 upper nibble)
 * Bytes 2,3: Y coordinate (12-bit: byte2 << 4 | byte3 lower nibble)
 * Byte 4: Touch strength
 *
 * IMPORTANT: Demo sets x_max=320, y_max=240 (swapped from display 240x320)
 * This means touch X corresponds to display Y (vertical) and vice versa.
 */
static esp_err_t cst328_read_touch(touch_point_t *point, uint8_t *num_points)
{
    uint8_t count_data[1];
    uint8_t touch_data[27];  // Enough for 5 touch points

    // Step 1: Read touch point count from 0xD005
    esp_err_t ret = cst328_read_reg(CST328_READ_NUMBER_REG, count_data, 1);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to read touch count: %s", esp_err_to_name(ret));
        return ret;
    }

    // Extract point count (lower 4 bits)
    *num_points = count_data[0] & 0x0F;

    if (*num_points == 0 || *num_points > CST328_MAX_POINTS) {
        // No touch or invalid - clear the register
        uint8_t clear = 0;
        cst328_write_reg(CST328_READ_NUMBER_REG, &clear, 1);
        return ESP_ERR_NOT_FOUND;
    }

    // Step 2: Read touch data from 0xD000 (27 bytes for up to 5 points)
    ret = cst328_read_reg(CST328_READ_XY_REG, touch_data, 27);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to read touch data: %s", esp_err_to_name(ret));
        return ret;
    }

    // Step 3: Clear the register to acknowledge read
    uint8_t clear = 0;
    cst328_write_reg(CST328_READ_NUMBER_REG, &clear, 1);

    // Step 4: Parse first touch point using demo's EXACT byte format
    // Demo uses buf[2], buf[3], buf[4] where buf[0]=count, buf[1..27]=data
    // So for our touch_data array (0xD000 data), use indices 1, 2, 3
    //
    // Log raw bytes for debugging
    ESP_LOGD(TAG, "Raw bytes: [0]=%02X [1]=%02X [2]=%02X [3]=%02X [4]=%02X",
             touch_data[0], touch_data[1], touch_data[2], touch_data[3], touch_data[4]);

    // Based on test data, bytes 2,3 contain the 0-320 range (touch X / display Y)
    // and bytes 1,3 contain the 0-240 range (touch Y / display X)
    // Raw touch X: 12-bit value from bytes 2 and 3 lower nibble (range 0-320, maps to display Y)
    uint16_t raw_x = (((uint16_t)touch_data[2] << 4) + (touch_data[3] & 0x0F));

    // Raw touch Y: 12-bit value from bytes 1 and 3 upper nibble (range 0-240, maps to display X)
    uint16_t raw_y = (((uint16_t)touch_data[1] << 4) + ((touch_data[3] & 0xF0) >> 4));

    ESP_LOGD(TAG, "Parsed: raw_x=%d (0-320), raw_y=%d (0-240)", raw_x, raw_y);

    // SWAP coordinates: touch X (0-320) -> display Y, touch Y (0-240) -> display X
    // This matches demo's x_max=V_RES(320), y_max=H_RES(240) configuration
    point->x = raw_y;  // Touch Y (0-240) becomes display X
    point->y = raw_x;  // Touch X (0-320) becomes display Y

    // Event and ID (for completeness)
    point->event = 0;
    point->id = 0;

    return ESP_OK;
}

/**
 * LVGL touch input read callback
 *
 * Always polls the hardware on every callback for reliable touch detection.
 * The CST328 I2C read is fast (~100-200µs) so polling is not a bottleneck.
 * Previous throttling logic caused missed touches due to timing edge cases.
 *
 * Release debouncing: CST328 can briefly report 0 points during a continuous
 * touch (especially during movement). We require several consecutive "no touch"
 * readings before actually releasing.
 */
static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    static touch_point_t last_point = {0};
    static bool last_pressed = false;
    static uint32_t touch_count = 0;
    static uint8_t release_debounce = 0;

    // Number of consecutive "no touch" readings required before releasing
    // At 10ms polling, 5 readings = 50ms debounce
    #define RELEASE_DEBOUNCE_COUNT 5

    touch_point_t point;
    uint8_t num_points = 0;

    // Clear interrupt flag (if set)
    s_touch_irq_pending = false;

    // Always poll hardware for reliable touch detection
    esp_err_t ret = cst328_read_touch(&point, &num_points);

    if (ret == ESP_OK && num_points > 0) {
        // Validate coordinates are within display bounds
        if (point.x >= LCD_WIDTH || point.y >= LCD_HEIGHT) {
            ESP_LOGW(TAG, "Touch out of bounds: x=%d, y=%d (max %dx%d)",
                     point.x, point.y, LCD_WIDTH, LCD_HEIGHT);
            // Don't release immediately - could be noise
            release_debounce++;
            if (release_debounce >= RELEASE_DEBOUNCE_COUNT) {
                data->state = LV_INDEV_STATE_RELEASED;
                last_pressed = false;
            } else {
                data->state = LV_INDEV_STATE_PRESSED;
            }
            data->point.x = last_point.x;
            data->point.y = last_point.y;
            return;
        }

        // Valid touch detected - reset debounce counter
        release_debounce = 0;

        // Touch is pressed
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = point.x;
        data->point.y = point.y;

        // Log touch events
        if (!last_pressed) {
            ESP_LOGI(TAG, "TOUCH DOWN: lvgl_x=%d, lvgl_y=%d",
                     (int)data->point.x, (int)data->point.y);
        } else if (touch_count % 10 == 0) {
            ESP_LOGI(TAG, "TOUCH MOVE: lvgl_x=%d, lvgl_y=%d", (int)data->point.x, (int)data->point.y);
        }

        // Store coordinates
        last_point.x = point.x;
        last_point.y = point.y;
        last_pressed = true;
        touch_count++;
    } else {
        // No touch detected - apply debouncing
        release_debounce++;

        if (release_debounce >= RELEASE_DEBOUNCE_COUNT) {
            // Confirmed release after debounce period
            if (last_pressed) {
                ESP_LOGI(TAG, "TOUCH UP: lvgl_x=%d, lvgl_y=%d", (int)last_point.x, (int)last_point.y);
                touch_count = 0;
            }
            data->state = LV_INDEV_STATE_RELEASED;
            last_pressed = false;
        } else {
            // Still in debounce period - keep reporting pressed at last position
            data->state = LV_INDEV_STATE_PRESSED;
        }

        data->point.x = last_point.x;
        data->point.y = last_point.y;
    }
}

bool touch_read(uint16_t *x, uint16_t *y)
{
    touch_point_t point;
    uint8_t num_points = 0;

    esp_err_t ret = cst328_read_touch(&point, &num_points);

    if (ret == ESP_OK && num_points > 0) {
        *x = point.x;
        *y = point.y;
        return true;
    }

    return false;
}

esp_err_t touch_driver_init(void)
{
    ESP_LOGI(TAG, "Initializing touch input driver on I2C port %d...", TOUCH_I2C_NUM);

    // Initialize dedicated I2C bus for touch (separate from other I2C peripherals)
    i2c_config_t i2c_cfg = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = TOUCH_SDA_PIN,
        .scl_io_num = TOUCH_SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = TOUCH_I2C_FREQ,
    };
    esp_err_t ret = i2c_param_config(TOUCH_I2C_NUM, &i2c_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Touch I2C config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = i2c_driver_install(TOUCH_I2C_NUM, I2C_MODE_MASTER, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Touch I2C driver install failed: %s", esp_err_to_name(ret));
        return ret;
    }
    ESP_LOGI(TAG, "Touch I2C bus initialized (SDA=%d, SCL=%d, %dHz)",
             TOUCH_SDA_PIN, TOUCH_SCL_PIN, TOUCH_I2C_FREQ);

    // Configure touch interrupt pin
    gpio_config_t int_cfg = {
        .pin_bit_mask = (1ULL << TOUCH_INT_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,  // CST328 interrupts on falling edge
    };
    gpio_config(&int_cfg);

    // Install GPIO ISR service and add handler
    gpio_install_isr_service(0);
    gpio_isr_handler_add(TOUCH_INT_PIN, touch_isr_handler, NULL);
    ESP_LOGI(TAG, "Touch interrupt configured on GPIO %d", TOUCH_INT_PIN);

    // Register LVGL input device
    lv_indev_t *indev = lv_indev_create();
    if (!indev) {
        ESP_LOGE(TAG, "Failed to create LVGL input device");
        return ESP_ERR_NO_MEM;
    }

    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read_cb);

    // Set input device read period to 10ms for responsive touch
    // Default may be too slow (30ms) or too fast causing excessive I2C traffic
    lv_timer_t *indev_timer = lv_indev_get_read_timer(indev);
    if (indev_timer) {
        lv_timer_set_period(indev_timer, 10);  // 10ms = 100Hz polling
        ESP_LOGI(TAG, "Touch indev polling period set to 10ms");
    }

    ESP_LOGI(TAG, "Touch input driver initialized successfully");

    // Test read to verify communication
    uint16_t x, y;
    if (touch_read(&x, &y)) {
        ESP_LOGI(TAG, "Touch test read: x=%d, y=%d", x, y);
    } else {
        ESP_LOGI(TAG, "No touch detected (expected when not touching)");
    }

    return ESP_OK;
}
