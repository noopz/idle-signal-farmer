idf_component_register(
    SRCS "display.c" "touch.c" "screens.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/main"
    REQUIRES driver esp_lcd lvgl__lvgl creature_storage catch_queue audio
)
