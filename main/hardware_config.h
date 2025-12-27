/**
 * Hardware Configuration for Waveshare ESP32-S3-Touch-LCD-2.8
 */

#pragma once

// =============================================================================
// Display (ST7789 via SPI)
// =============================================================================
#define LCD_HOST        SPI2_HOST
#define LCD_MOSI_PIN    45
#define LCD_SCLK_PIN    40
#define LCD_CS_PIN      42
#define LCD_DC_PIN      41
#define LCD_RST_PIN     39
#define LCD_BL_PIN      5

#define LCD_WIDTH       240
#define LCD_HEIGHT      320
#define LCD_PIXEL_CLK   (40 * 1000 * 1000)  // 40MHz (reduced from 80MHz to improve BLE coexistence)

// =============================================================================
// Touch Controller (CST328 via DEDICATED I2C bus)
// NOTE: Demo uses I2C_NUM_1 for touch, separate from other I2C peripherals
// =============================================================================
#define TOUCH_I2C_NUM   I2C_NUM_1   // Dedicated I2C bus for touch (matches demo)
#define TOUCH_SDA_PIN   1
#define TOUCH_SCL_PIN   3
#define TOUCH_INT_PIN   4
#define TOUCH_RST_PIN   2
#define TOUCH_I2C_ADDR  0x1A        // CST328 default address
#define TOUCH_I2C_FREQ  400000      // 400kHz

// =============================================================================
// Audio (PCM5101 DAC via I2S)
// =============================================================================
#define AUDIO_I2S_NUM   I2S_NUM_0
#define AUDIO_BCK_PIN   48
#define AUDIO_LRCK_PIN  38
#define AUDIO_DIN_PIN   47
#define AUDIO_SAMPLE_RATE   44100

// =============================================================================
// SD Card (via SPI)
// =============================================================================
#define SD_HOST         SPI3_HOST
#define SD_MISO_PIN     16
#define SD_MOSI_PIN     17
#define SD_SCLK_PIN     14
#define SD_CS_PIN       21

// =============================================================================
// Shared I2C Bus (RTC + IMU)
// =============================================================================
#define I2C_MASTER_NUM  I2C_NUM_1
#define I2C_SDA_PIN     11
#define I2C_SCL_PIN     10
#define I2C_FREQ_HZ     400000

// RTC (PCF85063ATL)
#define RTC_I2C_ADDR    0x51
#define RTC_INT_PIN     9

// IMU (QMI8658)
#define IMU_I2C_ADDR    0x6B
#define IMU_INT1_PIN    13
#define IMU_INT2_PIN    14
