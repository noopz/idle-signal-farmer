# screens.c Refactoring Plan

**Status:** Reviewed and validated by architecture and build experts.

## Problem
`screens.c` is 1,622 lines - too large for effective editing and exceeds token limits.

## Review Findings

### Critical Issues to Address
1. **CMakeLists.txt missing `fingerprint` dependency** - must fix before refactor
2. **nav_refresh_list() creates circular dependency** - move to screen_list.c
3. **3 helper functions must become non-static** and move to screen_common.c:
   - `get_rarity_color_hex()`
   - `get_rarity_name()`
   - `anim_opa_cb()`

### Validated
- All 21 functions accounted for
- No other circular dependencies
- Public API (screens.h) remains unchanged
- Event handlers can stay static (file-local)

## Current Structure Analysis

| Line Range | Function | Category |
|------------|----------|----------|
| 21-78 | Static variables, forward declarations | Shared |
| 83-112 | get_screen_creator, get_screen_name | Navigation |
| 114-195 | nav_init, nav_goto, nav_back | Navigation |
| 196-205 | nav_show_catch_overlay (legacy) | Catch |
| 206-331 | update_catch_overlay_content | Catch |
| 332-448 | nav_check_catch_queue | Catch |
| 449-478 | nav_hide_catch_overlay, nav_get_current_screen, nav_refresh_list | Navigation |
| 487-555 | create_splash_screen | Splash |
| 556-661 | create_list_screen | List |
| 662-766 | create_device_avatar | Shared/Detail |
| 767-1003 | create_detail_screen | Detail |
| 1004-1308 | create_stats_screen | Stats |
| 1309-1338 | get_rarity_color_hex, get_rarity_name | Shared |
| 1339-1459 | populate_list_content, create_creature_entry | List |
| 1460-1527 | back_button_event_cb, stats/sort button handlers | List |
| 1528-1566 | list_item_event_cb, list_item_delete_cb | List |
| 1567-1622 | catch button event handlers | Catch |

## Proposed New Structure

### 1. `screen_common.h` (NEW - internal header)
Shared types, extern declarations for cross-file state:
- `extern` declarations for shared state (s_current_screen, s_selected_creature_hash)
- Common helper function declarations
- ~40 lines

### 2. `screen_common.c` (NEW)
Shared utilities used by multiple screens:
- get_rarity_color_hex()
- get_rarity_name()
- anim_opa_cb()
- Shared static state that needs cross-file access
- ~80 lines

### 3. `nav.c` (NEW)
Navigation stack and screen management:
- nav_init()
- nav_goto()
- nav_back()
- nav_get_current_screen()
- nav_refresh_list()
- get_screen_creator()
- get_screen_name()
- Navigation stack state (s_nav_stack, s_nav_stack_depth, s_current_screen)
- ~180 lines

### 4. `screen_splash.c` (NEW)
Splash screen only:
- create_splash_screen()
- ~80 lines

### 5. `screen_list.c` (NEW)
List view and related:
- create_list_screen()
- populate_list_content()
- create_creature_entry()
- sort_button_event_cb()
- stats_button_event_cb()
- list_item_event_cb()
- list_item_delete_cb()
- List-specific state (s_list_content, s_current_sort_mode, s_sort_button_label)
- ~450 lines

### 6. `screen_detail.c` (NEW)
Detail view:
- create_detail_screen()
- create_device_avatar()
- back_button_event_cb()
- Detail-specific state (s_selected_creature_hash)
- ~350 lines

### 7. `screen_stats.c` (NEW)
Stats view:
- create_stats_screen()
- ~320 lines

### 8. `screen_catch.c` (NEW)
Catch overlay system:
- nav_check_catch_queue()
- nav_show_catch_overlay()
- nav_hide_catch_overlay()
- update_catch_overlay_content()
- catch_next_button_event_cb()
- catch_skip_all_button_event_cb()
- catch_done_button_event_cb()
- Catch-specific state (s_catch_overlay)
- ~350 lines

### 9. `screens.c` (KEEP - minimal)
Entry point that ties everything together:
- Include all screen_*.c files OR
- Re-export public API from screens.h
- ~20 lines (or delete if using separate compilation)

## File Size Summary

| File | Estimated Lines |
|------|-----------------|
| screen_common.h | 40 |
| screen_common.c | 80 |
| nav.c | 180 |
| screen_splash.c | 80 |
| screen_list.c | 450 |
| screen_detail.c | 350 |
| screen_stats.c | 320 |
| screen_catch.c | 350 |
| **Total** | **1,850** |

Slight increase due to headers/includes, but no file exceeds 450 lines.

## Shared State Strategy

Some state needs to be accessible across files:
- `s_current_screen` - needed by nav.c and screen creators
- `s_selected_creature_hash` - set by list, used by detail
- `s_list_content` - needed for nav_refresh_list()

Options:
1. **Getter/setter functions** (cleanest, slight overhead)
2. **extern declarations in screen_common.h** (simple, less encapsulation)
3. **Single state struct with extern** (organized, easy to extend)

Recommendation: Option 2 for simplicity, migrate to Option 1 later if needed.

## Build Integration

Update `components/display/CMakeLists.txt`:
```cmake
idf_component_register(
    SRCS
        "display.c"
        "touch.c"
        "nav.c"
        "screen_common.c"
        "screen_splash.c"
        "screen_list.c"
        "screen_detail.c"
        "screen_stats.c"
        "screen_catch.c"
    INCLUDE_DIRS "include"
    REQUIRES lvgl creature_storage catch_queue audio fingerprint
    PRIV_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/main"
)
```

## Migration Steps

1. Create `screen_common.h` with shared declarations
2. Create `screen_common.c` with utility functions
3. Create `nav.c` - extract navigation logic
4. Create `screen_splash.c` - extract splash screen
5. Create `screen_list.c` - extract list screen + handlers
6. Create `screen_detail.c` - extract detail screen + avatar
7. Create `screen_stats.c` - extract stats screen
8. Create `screen_catch.c` - extract catch overlay system
9. Update CMakeLists.txt
10. Delete original screens.c (or keep as stub)
11. Build and test

## Risk Mitigation

- Each step should be followed by a build test
- Keep original screens.c until fully validated
- Static functions becoming non-static need careful header management
- Event callbacks need to remain accessible (static within their file is fine)

## Dependencies Between Files

```
screen_common.h
      ↑
      ├── nav.c (uses screen creators)
      ├── screen_splash.c
      ├── screen_list.c (uses nav functions)
      ├── screen_detail.c (uses common helpers)
      ├── screen_stats.c (uses common helpers)
      └── screen_catch.c (uses nav functions, common helpers)
```

nav.c needs function pointers to screen creators, so either:
- Forward declare creators in screen_common.h
- Have nav.c include individual screen headers
- Use a registration pattern (over-engineered for this)

Simplest: screen_common.h declares all create_*_screen() functions.
