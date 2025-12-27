/**
 * LVGL Configuration for ESP32-S3 BLE Pokedex
 *
 * Display: ST7789, 240x320, RGB565
 * Memory: ESP32-S3 with PSRAM
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* =============================================================================
 * COLOR SETTINGS
 * ============================================================================= */

/* Color depth: 16 bit per pixel (RGB565) for ST7789 */
#define LV_COLOR_DEPTH 16

/* Swap the 2 bytes of RGB565 color for ST7789 via SPI */
#define LV_COLOR_16_SWAP 1

/* Enable chroma keying for transparency */
#define LV_COLOR_CHROMA_KEY_HEX 0x00FF00

/* =============================================================================
 * MEMORY SETTINGS
 * ============================================================================= */

/* Enable custom malloc/free functions */
#define LV_USE_STDLIB_MALLOC    LV_STDLIB_ESP_IDF
#define LV_USE_STDLIB_STRING    LV_STDLIB_ESP_IDF
#define LV_USE_STDLIB_SPRINTF   LV_STDLIB_ESP_IDF

/* Memory size for LVGL's internal graphics buffer (in bytes)
 * For ESP32-S3 with PSRAM, we can afford larger buffers */
#define LV_MEM_SIZE (64U * 1024U)  /* 64KB */

/* Use PSRAM for large allocations */
#define LV_MEM_POOL_INCLUDE "esp_heap_caps.h"
#define LV_MEM_POOL_ALLOC(size)   heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#define LV_MEM_POOL_FREE(ptr)     heap_caps_free(ptr)

/* =============================================================================
 * DISPLAY SETTINGS
 * ============================================================================= */

/* Default display refresh period in milliseconds */
/* Reduced from 16ms (60 FPS) to reduce SPI conflicts with BLE DMA */
#define LV_DEF_REFR_PERIOD 33  /* ~30 FPS */

/* Horizontal and vertical resolution of the display */
#define LV_HOR_RES_MAX 240
#define LV_VER_RES_MAX 320

/* Default DPI - affects default sizes */
#define LV_DPI_DEF 130

/* Use two buffers for rendering to avoid tearing */
#define LV_DISPLAY_RENDER_MODE LV_DISPLAY_RENDER_MODE_PARTIAL

/* =============================================================================
 * FONT SETTINGS
 * ============================================================================= */

/* Enable built-in fonts */
#define LV_FONT_MONTSERRAT_8  0
#define LV_FONT_MONTSERRAT_10 0
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_18 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_22 0
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_26 0
#define LV_FONT_MONTSERRAT_28 0
#define LV_FONT_MONTSERRAT_30 0
#define LV_FONT_MONTSERRAT_32 0
#define LV_FONT_MONTSERRAT_34 0
#define LV_FONT_MONTSERRAT_36 0
#define LV_FONT_MONTSERRAT_38 0
#define LV_FONT_MONTSERRAT_40 0
#define LV_FONT_MONTSERRAT_42 0
#define LV_FONT_MONTSERRAT_44 0
#define LV_FONT_MONTSERRAT_46 0
#define LV_FONT_MONTSERRAT_48 0

/* Default font */
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* Enable subpixel rendering for smoother text */
#define LV_FONT_SUBPX_BGR 0

/* =============================================================================
 * WIDGETS
 * ============================================================================= */

/* Enable all widgets - we'll need them for the UI */
#define LV_USE_ANIMIMG      1
#define LV_USE_ARC          1
#define LV_USE_BAR          1
#define LV_USE_BUTTON       1
#define LV_USE_BUTTONMATRIX 1
#define LV_USE_CALENDAR     0  /* Disable calendar to save memory */
#define LV_USE_CANVAS       1
#define LV_USE_CHART        1
#define LV_USE_CHECKBOX     1
#define LV_USE_DROPDOWN     1
#define LV_USE_IMAGE        1
#define LV_USE_IMAGEBUTTON  1
#define LV_USE_KEYBOARD     0  /* No keyboard needed */
#define LV_USE_LABEL        1
#define LV_USE_LED          1
#define LV_USE_LINE         1
#define LV_USE_LIST         1
#define LV_USE_MENU         1
#define LV_USE_MSGBOX       1
#define LV_USE_ROLLER       1
#define LV_USE_SCALE        1
#define LV_USE_SLIDER       1
#define LV_USE_SPAN         1
#define LV_USE_SPINBOX      0
#define LV_USE_SPINNER      1
#define LV_USE_SWITCH       1
#define LV_USE_TEXTAREA     0  /* No text input needed */
#define LV_USE_TABLE        1
#define LV_USE_TABVIEW      1
#define LV_USE_TILEVIEW     1
#define LV_USE_WIN          0

/* =============================================================================
 * THEMES
 * ============================================================================= */

/* Enable default theme */
#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 1  /* Dark theme for better contrast */

/* =============================================================================
 * LAYOUTS
 * ============================================================================= */

#define LV_USE_FLEX  1
#define LV_USE_GRID  1

/* =============================================================================
 * OTHER FEATURES
 * ============================================================================= */

/* Enable animations */
#define LV_USE_ANIMATION 1

/* Enable shadows */
#define LV_USE_SHADOW 1

/* Enable gradients */
#define LV_USE_GRADIENT 1

/* Enable dithering for gradients */
#define LV_GRADIENT_MAX_STOPS 2

/* Enable image transformations (zoom, rotate) */
#define LV_USE_IMAGE_TRANSFORM 1

/* Enable outline */
#define LV_USE_OUTLINE 1

/* Enable pattern */
#define LV_USE_PATTERN 0

/* Enable anti-aliasing */
#define LV_USE_ANTI_ALIASING 1

/* Enable opacity */
#define LV_USE_OPA_SCALE 1

/* Enable image decoder for PNG, JPG, BMP, GIF */
#define LV_USE_BMP  0  /* Disable to save memory */
#define LV_USE_PNG  0  /* Disable to save memory */
#define LV_USE_SJPG 0  /* Disable to save memory */
#define LV_USE_GIF  0  /* Disable to save memory */
#define LV_USE_RLE  1  /* Enable RLE for compressed images */

/* Enable FreeType for vector fonts */
#define LV_USE_FREETYPE 0  /* Disable to save memory */

/* =============================================================================
 * LOGGING
 * ============================================================================= */

/* Enable logging */
#define LV_USE_LOG 1
#if LV_USE_LOG
    /* How important log should be added:
     * LV_LOG_LEVEL_TRACE       A lot of logs to give detailed information
     * LV_LOG_LEVEL_INFO        Log important events
     * LV_LOG_LEVEL_WARN        Log if something unwanted happened but didn't cause a problem
     * LV_LOG_LEVEL_ERROR       Only critical issues, when the system may fail
     * LV_LOG_LEVEL_USER        Only user messages
     * LV_LOG_LEVEL_NONE        Do not log anything */
    #define LV_LOG_LEVEL LV_LOG_LEVEL_WARN

    /* Use ESP-IDF logging */
    #define LV_LOG_PRINTF 0
    #define LV_LOG_USE_TIMESTAMP 1
#endif

/* =============================================================================
 * PERFORMANCE SETTINGS
 * ============================================================================= */

/* Maximum buffer size for transformation operations */
#define LV_DRAW_BUF_STRIDE_ALIGN 1

/* Use draw buffer alignment for better DMA performance */
#define LV_DRAW_BUF_ALIGN 4

/* Enable or disable palette/indexed colors */
#define LV_USE_INDEXED_DRAW_BUF 0

/* =============================================================================
 * ASSERTIONS
 * ============================================================================= */

/* Enable asserts for debugging */
#define LV_USE_ASSERT_NULL          1
#define LV_USE_ASSERT_MALLOC        1
#define LV_USE_ASSERT_STYLE         0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ           0

#define LV_ASSERT_HANDLER_INCLUDE <stdint.h>
#define LV_ASSERT_HANDLER while(1);

/* =============================================================================
 * TICK INTERFACE
 * ============================================================================= */

/* Tick source will be provided by ESP32 timer */
#define LV_TICK_CUSTOM 1
#if LV_TICK_CUSTOM
    #define LV_TICK_CUSTOM_INCLUDE "esp_timer.h"
    #define LV_TICK_CUSTOM_SYS_TIME_EXPR (esp_timer_get_time() / 1000)
#endif

/* =============================================================================
 * OTHERS
 * ============================================================================= */

/* Enable snapshot support */
#define LV_USE_SNAPSHOT 1

/* Enable performance monitor */
#define LV_USE_PERF_MONITOR 0

/* Enable memory monitor */
#define LV_USE_MEM_MONITOR 0

/* Enable FPS monitor */
#define LV_USE_REFR_DEBUG 0

/* Enable observer pattern */
#define LV_USE_OBSERVER 1

/* Enable fragment */
#define LV_USE_FRAGMENT 0

/* Enable IME pinyin */
#define LV_USE_IME_PINYIN 0

/* Enable file system for images */
#define LV_USE_FS_STDIO 0
#define LV_USE_FS_POSIX 0
#define LV_USE_FS_WIN32 0
#define LV_USE_FS_FATFS 0
#define LV_USE_FS_LITTLEFS 0

#endif /* LV_CONF_H */
