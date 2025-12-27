idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        ble_scanner
        fingerprint
        display
        audio
        sdcard
        ble_log
        signal_farmer
        lvgl__lvgl
)
