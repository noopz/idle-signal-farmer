idf_component_register(
    SRCS "display.c" "touch.c" "nav.c" "screen_common.c" "screen_splash.c" "screenshot.c" "sf_ui.c" "sf_upgrades_ui.c" "sf_tiers_ui.c" "sf_stats_ui.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/main"
    REQUIRES driver esp_lcd lvgl__lvgl audio fingerprint signal_farmer
)
