idf_component_register(
    SRCS "sf_state.c" "sf_rewards.c" "sf_upgrades.c" "sf_tiers.c" "sf_mechanics.c"
    INCLUDE_DIRS "include"
    REQUIRES nvs_flash
    PRIV_REQUIRES fingerprint
)
