idf_component_register(
    SRCS "fingerprint.c"
    INCLUDE_DIRS "include"
    REQUIRES ble_scanner ble_log signal_farmer display
    PRIV_REQUIRES mbedtls
)
