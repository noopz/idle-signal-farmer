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

// CST328 Touch Controller Registers
#define CST328_REG_TOUCH_DATA   0x00  // Touch data register
#define CST328_MAX_POINTS       5     // Maximum touch points supported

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
 * Read touch data from CST328 via I2C
 *
 * CST328 Register Format:
 * Byte 0: Number of touch points (0-5)
 * For each touch point (6 bytes):
 *   Byte 0: X_H (bits 7-4) | Event (bits 3-0)
 *   Byte 1: X_L (bits 7-0)
 *   Byte 2: Y_H (bits 7-4) | ID (bits 3-0)
 *   Byte 3: Y_L (bits 7-0)
 *   Byte 4: Pressure (not used)
 *   Byte 5: Reserved
 */
static esp_err_t cst328_read_touch(touch_point_t *point, uint8_t *num_points)
{
    uint8_t data[32];  // Enough for header + 5 touch points

    // Read touch data starting from register 0x00
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (TOUCH_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, CST328_REG_TOUCH_DATA, true);
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (TOUCH_I2C_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, data, sizeof(data), I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(TOUCH_I2C_NUM, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);

    if (ret != ESP_OK) {
        return ret;
    }

    // Parse touch data
    *num_points = data[0] & 0x0F;  // Number of touch points

    if (*num_points > 0 && *num_points <= CST328_MAX_POINTS) {
        // Parse first touch point (we only use the first one for now)
        uint8_t offset = 1;  // Skip the count byte

        point->event = data[offset] & 0x0F;
        point->x = ((data[offset] & 0xF0) << 4) | data[offset + 1];
        point->id = data[offset + 2] & 0x0F;
        point->y = ((data[offset + 2] & 0xF0) << 4) | data[offset + 3];

        return ESP_OK;
    }

    return ESP_ERR_NOT_FOUND;
}

/**
 * LVGL touch input read callback
 */
static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    static touch_point_t last_point = {0};
    static bool last_pressed = false;

    touch_point_t point;
    uint8_t num_points = 0;

    // Only read if interrupt is pending for efficiency
    // If no interrupt, report the last known state
    if (s_touch_irq_pending || last_pressed) {
        s_touch_irq_pending = false;

        esp_err_t ret = cst328_read_touch(&point, &num_points);

        if (ret == ESP_OK && num_points > 0) {
            // Touch is pressed
            data->state = LV_INDEV_STATE_PRESSED;
            data->point.x = point.x;
            data->point.y = point.y;

            last_point = point;
            last_pressed = true;

            ESP_LOGD(TAG, "Touch: x=%d, y=%d, event=%d", point.x, point.y, point.event);
        } else {
            // No touch detected
            data->state = LV_INDEV_STATE_RELEASED;
            data->point.x = last_point.x;
            data->point.y = last_point.y;

            last_pressed = false;
        }
    } else {
        // No interrupt, report released state with last known position
        data->state = LV_INDEV_STATE_RELEASED;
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
    ESP_LOGI(TAG, "Initializing touch input driver...");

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

    // Register LVGL input device
    lv_indev_t *indev = lv_indev_create();
    if (!indev) {
        ESP_LOGE(TAG, "Failed to create LVGL input device");
        return ESP_ERR_NO_MEM;
    }

    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read_cb);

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
