idf_component_register(
    SRCS "creature_storage.c"
    INCLUDE_DIRS "include"
    REQUIRES fatfs json nvs_flash esp_timer catch_queue sdcard
)
