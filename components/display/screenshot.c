/**
 * Screenshot Utility
 *
 * Captures the current LVGL display and outputs it over serial
 * as hex-encoded RGB565 data that can be decoded to an image.
 *
 * Usage:
 *   1. Type 'ss' or 'screenshot' in serial terminal
 *   2. Run: python tools/decode_screenshot.py --port /dev/cu.usbmodem2101 -o screenshot.png
 */

#include "screenshot.h"
#include "hardware_config.h"

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "lvgl.h"
#include "src/others/snapshot/lv_snapshot.h"

static const char *TAG = "screenshot";

/**
 * Capture screenshot by rendering to a temporary buffer
 */
esp_err_t screenshot_capture(void)
{
    // Just call the hex version for now
    return screenshot_capture_hex();
}

/**
 * Capture screenshot and output as hex (safer for serial terminals)
 *
 * This uses LVGL's snapshot feature to render the entire screen.
 */
esp_err_t screenshot_capture_hex(void)
{
    ESP_LOGI(TAG, "Capturing screenshot...");

    // Get the active screen
    lv_obj_t *screen = lv_scr_act();
    if (!screen) {
        ESP_LOGE(TAG, "No active screen");
        return ESP_ERR_INVALID_STATE;
    }

    // Get screen dimensions
    lv_obj_update_layout(screen);
    int32_t w = lv_obj_get_width(screen);
    int32_t h = lv_obj_get_height(screen);

    // Calculate stride (bytes per row, 4-byte aligned)
    uint32_t stride = (w * 2 + 3) & ~3;
    size_t buf_size = stride * h;

    // Allocate buffer from PSRAM
    void *buf = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf) {
        ESP_LOGE(TAG, "Failed to allocate screenshot buffer");
        return ESP_ERR_NO_MEM;
    }

    // Create draw buffer struct
    lv_draw_buf_t *draw_buf = heap_caps_malloc(sizeof(lv_draw_buf_t), MALLOC_CAP_8BIT);
    if (!draw_buf) {
        heap_caps_free(buf);
        ESP_LOGE(TAG, "Failed to allocate draw_buf struct");
        return ESP_ERR_NO_MEM;
    }

    // Initialize and render
    lv_draw_buf_init(draw_buf, w, h, LV_COLOR_FORMAT_RGB565, stride, buf, buf_size);
    lv_result_t res = lv_snapshot_take_to_draw_buf(screen, LV_COLOR_FORMAT_RGB565, draw_buf);
    if (res != LV_RESULT_OK) {
        ESP_LOGE(TAG, "Snapshot render failed");
        heap_caps_free(buf);
        heap_caps_free(draw_buf);
        return ESP_FAIL;
    }

    lv_draw_buf_t *snapshot = draw_buf;

    int width = snapshot->header.w;
    int height = snapshot->header.h;
    ESP_LOGI(TAG, "Snapshot taken: %dx%d", width, height);

    // Output with markers and dimensions
    printf("\n===SCREENSHOT_HEX_START===\n");
    printf("WIDTH:%d\n", width);
    printf("HEIGHT:%d\n", height);
    printf("FORMAT:RGB565\n");
    printf("DATA:\n");

    // Get pointer to pixel data
    const uint16_t *pixels = (const uint16_t *)snapshot->data;

    // Output pixel data as hex, line by line
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            uint16_t pixel = pixels[y * width + x];
            printf("%04X", pixel);
        }
        printf("\n");
        // Yield periodically to avoid watchdog
        if (y % 16 == 0) {
            vTaskDelay(1);
        }
    }

    printf("===SCREENSHOT_HEX_END===\n");

    // Free the manually allocated buffers
    heap_caps_free(buf);
    heap_caps_free(draw_buf);

    ESP_LOGI(TAG, "Screenshot complete");
    return ESP_OK;
}
