idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        ble_scanner
        fingerprint
        creature_storage
        display
        audio
        sdcard
        lvgl__lvgl
)
