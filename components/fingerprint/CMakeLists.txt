idf_component_register(
    SRCS "fingerprint.c"
    INCLUDE_DIRS "include"
    REQUIRES creature_storage ble_scanner ble_log
    PRIV_REQUIRES mbedtls
)
