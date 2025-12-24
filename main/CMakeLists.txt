idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        ble_scanner
        fingerprint
        creature_storage
        catch_queue
        display
        audio
        sdcard
        ble_log
        signal_farmer
        lvgl__lvgl
)
