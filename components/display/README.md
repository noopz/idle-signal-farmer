# Display Component

Handles the ST7789 LCD display, CST328 touch controller, and LVGL-based UI with screen navigation.

## Files

### Core Display
- `display.c` / `display.h` - LCD hardware driver and LVGL initialization
- `touch.c` / `touch.h` - Capacitive touch controller driver

### Screen Navigation System
- `screens.c` / `screens.h` - Navigation stack and screen management
- `NAVIGATION.md` - Architecture and design documentation
- `EXAMPLE_USAGE.md` - Code examples and usage patterns
- `IMPLEMENTATION_SUMMARY.md` - Detailed implementation notes

## Quick Start

### Initialization

```c
#include "display.h"

// Initialize display and navigation system
display_init();

// Show splash screen
display_show_splash();
vTaskDelay(pdMS_TO_TICKS(2000));

// Show main screen
display_show_collection();
```

### Main Loop

```c
while (1) {
    display_update();  // Call LVGL timer handler
    vTaskDelay(pdMS_TO_TICKS(16));  // ~60fps
}
```

### Navigation

```c
// Show different screens
display_show_collection();  // Main list
display_show_stats();       // Statistics
display_show_creature_detail(hash);  // Detail view

// Show catch overlay
display_show_catch_animation("AirPods Pro", 3);
```

## API Reference

### Display Functions (display.h)

| Function | Description |
|----------|-------------|
| `display_init()` | Initialize hardware and LVGL |
| `display_show_splash()` | Show splash screen |
| `display_show_collection()` | Show main creature list |
| `display_show_creature_detail(hash)` | Show creature details |
| `display_show_catch_animation(name, rarity)` | Show catch overlay |
| `display_show_stats()` | Show collection statistics |
| `display_update()` | Update LVGL (call in main loop) |
| `display_get_width()` | Get display width (240) |
| `display_get_height()` | Get display height (320) |

### Navigation Functions (screens.h)

| Function | Description |
|----------|-------------|
| `nav_init()` | Initialize navigation (called by display_init) |
| `nav_goto(screen, data)` | Navigate to screen |
| `nav_back()` | Go back in navigation stack |
| `nav_show_catch_overlay(name, rarity)` | Show modal overlay |
| `nav_hide_catch_overlay()` | Hide overlay |
| `nav_get_current_screen()` | Get current screen type |

### Screen Types

```c
typedef enum {
    SCREEN_SPLASH,   // Initial splash
    SCREEN_LIST,     // Main creature list (root)
    SCREEN_DETAIL,   // Creature details
    SCREEN_STATS,    // Collection statistics
} screen_type_t;
```

## Hardware Configuration

Display is configured in `main/hardware_config.h`:

- **Resolution**: 240x320 pixels (portrait)
- **Controller**: ST7789 via SPI
- **Touch**: CST328 via I2C (5-point capacitive)
- **Backlight**: GPIO control

## Thread Safety

All display functions are thread-safe. They internally use LVGL mutex for protection.

If using navigation API directly:
```c
lvgl_lock();
nav_goto(SCREEN_LIST, NULL);
lvgl_unlock();
```

## Memory Usage

- **Navigation stack**: ~96 bytes
- **Current screen**: 1-2 KB
- **LVGL buffers**: 2 × (240 × 40 × 2) = 38.4 KB (in PSRAM)
- **Code**: ~10 KB flash

## Screen Flow

```
SPLASH → LIST ⟷ STATS
           ↓
         DETAIL

Overlay (catch notification) can appear on any screen
```

## Documentation

- **NAVIGATION.md** - Complete architecture guide
- **EXAMPLE_USAGE.md** - Usage examples and patterns
- **IMPLEMENTATION_SUMMARY.md** - Implementation details

## Dependencies

- ESP-IDF LCD driver (`esp_lcd`)
- LVGL graphics library (`lvgl__lvgl`)
- I2C driver (for touch)
- SPI driver (for display)

## Building

Component is automatically included in main project build:

```bash
idf.py build
idf.py flash monitor
```
