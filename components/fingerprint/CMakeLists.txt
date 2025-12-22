idf_component_register(
    SRCS "fingerprint.c"
    INCLUDE_DIRS "include"
    REQUIRES creature_storage ble_scanner
    PRIV_REQUIRES mbedtls
)
