idf_component_register(
    SRCS "fingerprint.c"
    INCLUDE_DIRS "include"
    REQUIRES creature_storage ble_scanner ble_log signal_farmer
    PRIV_REQUIRES mbedtls
)
