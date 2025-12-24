idf_component_register(
    SRCS "display.c" "touch.c" "nav.c" "screen_common.c" "screen_splash.c" "screen_list.c" "screen_detail.c" "screen_stats.c" "screen_catch.c" "screenshot.c" "sf_ui.c" "sf_upgrades_ui.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/main"
    REQUIRES driver esp_lcd lvgl__lvgl creature_storage catch_queue audio fingerprint signal_farmer
)
