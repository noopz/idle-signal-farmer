# LVGL Screen Navigation System

## Overview

This navigation system implements a stack-based screen management system using LVGL patterns. Screens are created on demand and transitions use LVGL's built-in animation system.

## Architecture

### Screen Types

- **SCREEN_SPLASH**: Initial splash screen with app title
- **SCREEN_LIST**: Main pokedex list view (root screen)
- **SCREEN_DETAIL**: Individual creature detail view
- **SCREEN_STATS**: Collection statistics view

### Navigation Stack

The navigation stack maintains a history of screens up to `NAV_STACK_MAX_DEPTH` (8 levels). When navigating to a new screen, the current screen is pushed to the stack. When going back, the top of the stack is popped and that screen is recreated.

**Important**: LVGL screens are **created on demand** each time they are navigated to. This ensures that screen data is always fresh and prevents memory issues from keeping multiple screens in memory.

### Overlay System

The catch overlay is **not a separate screen** - it's a modal overlay that appears on top of the current screen. It uses a semi-transparent background and is created/destroyed as needed.

## API Usage

### Initialization

```c
// Called automatically by display_init()
esp_err_t ret = nav_init();
```

### Navigation

```c
// Navigate to a screen
nav_goto(SCREEN_LIST, NULL);

// Navigate to detail screen with data
uint8_t creature_hash[8] = {...};
nav_goto(SCREEN_DETAIL, creature_hash);

// Go back to previous screen
if (!nav_back()) {
    ESP_LOGW(TAG, "Already at root screen");
}

// Get current screen
screen_type_t current = nav_get_current_screen();
```

### Overlays

```c
// Show catch overlay
nav_show_catch_overlay("AirPods Pro", 3);  // rarity 1-5

// Hide overlay (called automatically by OK button)
nav_hide_catch_overlay();
```

## Screen Flow

```
SPLASH (auto-loads at startup)
   │
   ↓
LIST (root - main pokedex view)
   ├─→ STATS (back returns to LIST)
   └─→ DETAIL (back returns to LIST)
```

## Transition Animations

- **Forward navigation**: Fade in (300ms)
- **Back navigation**: Fade out (300ms)
- **Overlay show**: Fade in (300ms)

All animations use `lv_screen_load_anim()` for smooth transitions.

## Event Handling

Each screen creates its own event handlers for buttons and interactive elements:

- **Back buttons**: Call `nav_back()`
- **Navigation buttons**: Call `nav_goto(target_screen, data)`
- **List items**: Navigate to detail view with creature data

## Thread Safety

All navigation functions should be called with LVGL mutex locked:

```c
lvgl_lock();
nav_goto(SCREEN_LIST, NULL);
lvgl_unlock();
```

The higher-level `display_show_*()` functions handle locking automatically.

## Memory Management

- Screens are created on demand and destroyed when navigating away
- Only the current screen and overlay (if shown) exist in memory
- The navigation stack stores screen types and data pointers, not full screen objects
- Data pointers in the stack are NOT automatically freed - caller must manage

## Future Enhancements

1. **Screen caching**: Keep frequently-used screens in memory
2. **Custom transitions**: Different animations for different screen types
3. **Gesture support**: Swipe left/right for navigation
4. **Deep linking**: Navigate to specific screen with full context
5. **Animation callbacks**: Trigger actions when transitions complete
