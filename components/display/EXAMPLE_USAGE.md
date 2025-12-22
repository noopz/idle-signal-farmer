# Navigation System Usage Examples

## Basic Navigation Flow

### At Startup (main.c)

```c
void app_main(void) {
    // Initialize display (automatically calls nav_init)
    display_init();

    // Show splash screen for 2 seconds
    display_show_splash();
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Navigate to main list view
    display_show_collection();

    // Main loop
    while (1) {
        display_update();  // Updates LVGL
        vTaskDelay(pdMS_TO_TICKS(16));
    }
}
```

### Showing Creature Details

```c
// When user taps a creature in the list
uint8_t creature_hash[8] = {0x7A, 0x3F, 0x01, 0xC8, 0x9B, 0x2E, 0x44, 0xF1};
display_show_creature_detail(creature_hash);

// This calls: nav_goto(SCREEN_DETAIL, creature_hash)
```

### Showing Statistics

```c
// When user taps "STATS" button
display_show_stats();

// This calls: nav_goto(SCREEN_STATS, NULL)
```

### Catch Overlay (New Creature Found)

```c
// In BLE scanner callback when new fingerprint discovered
void on_new_creature_discovered(const char *name, uint8_t rarity) {
    // Show catch overlay on top of current screen
    display_show_catch_animation(name, rarity);

    // Play sound based on rarity
    audio_play_catch_sound(rarity);
}

// User clicks OK button on overlay
// -> Automatically calls nav_hide_catch_overlay()
```

## Advanced Usage

### Custom Screen Events

```c
// In screens.c, example of list item handler
static void list_item_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        // Get creature hash from event user data
        uint8_t *hash = lv_event_get_user_data(e);
        nav_goto(SCREEN_DETAIL, hash);
    }
}

// When creating list items
lv_obj_t *item = lv_button_create(parent);
lv_obj_add_event_cb(item, list_item_event_cb, LV_EVENT_CLICKED, creature_hash);
```

### Direct Navigation API

```c
// If you need direct access (must lock LVGL mutex)
#include "screens.h"

lvgl_lock();

// Check current screen
if (nav_get_current_screen() == SCREEN_LIST) {
    // Navigate to stats
    nav_goto(SCREEN_STATS, NULL);
}

// Or go back
nav_back();

lvgl_unlock();
```

## Screen-Specific Features

### Splash Screen
- Auto-created at startup via nav_init()
- Shows "BLE POKEDEX" title
- Typically shown for 2 seconds then transitions to LIST

### List Screen
- Root screen (back button returns here)
- Header with title and creature count
- Scrollable list area (currently placeholder)
- Footer with "STATS" button and scan status
- Planned: Tap entries to view details

### Detail Screen
- Back button in header
- Shows creature information (currently placeholder)
- Will display: name, rarity, fingerprint, stats, services
- Back button returns to LIST

### Stats Screen
- Back button in header
- Shows collection statistics (currently placeholder)
- Will display: total count, rarity breakdown, manufacturers, session info
- Back button returns to LIST

### Catch Overlay
- NOT a screen - appears over current screen
- Semi-transparent black background (70% opacity)
- Centered card with creature info
- Shows: "NEW ENTRY!" title, name, rarity stars
- OK button dismisses overlay
- Fade in/out animation

## Testing Navigation

### Test Sequence 1: Basic Flow
1. Power on → SPLASH screen
2. Wait 2s → LIST screen
3. Tap "STATS" → STATS screen
4. Tap "< Back" → LIST screen

### Test Sequence 2: Catch Overlay
1. Start at LIST screen
2. Simulate new creature discovery
3. Overlay appears on top of LIST
4. Tap "OK" → Overlay disappears, LIST still visible

### Test Sequence 3: Detail Navigation
1. Start at LIST screen
2. Tap creature entry → DETAIL screen
3. Tap "< Back" → LIST screen
4. Tap "STATS" → STATS screen
5. Tap "< Back" → LIST screen

## Common Patterns

### Adding a New Screen Type

1. Add enum to screens.h:
```c
typedef enum {
    SCREEN_SPLASH,
    SCREEN_LIST,
    SCREEN_DETAIL,
    SCREEN_STATS,
    SCREEN_SETTINGS,  // NEW
} screen_type_t;
```

2. Create screen function in screens.c:
```c
static lv_obj_t *create_settings_screen(void *data) {
    lv_obj_t *screen = lv_obj_create(NULL);
    // ... build UI ...
    return screen;
}
```

3. Add to screen creator switch:
```c
static lv_obj_t *(*get_screen_creator(screen_type_t screen))(void *) {
    switch (screen) {
        // ...
        case SCREEN_SETTINGS:
            return create_settings_screen;
    }
}
```

4. Add to screen name function:
```c
static const char *get_screen_name(screen_type_t screen) {
    switch (screen) {
        // ...
        case SCREEN_SETTINGS: return "SETTINGS";
    }
}
```

### Adding Navigation Buttons

```c
// Create button in parent screen
lv_obj_t *btn = lv_button_create(parent);
lv_obj_add_event_cb(btn, my_button_handler, LV_EVENT_CLICKED, NULL);

// Event handler
static void my_button_handler(lv_event_t *e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        nav_goto(TARGET_SCREEN, optional_data);
    }
}
```
