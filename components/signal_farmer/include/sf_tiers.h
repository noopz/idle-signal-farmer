#pragma once
#include "sf_types.h"
#include "esp_err.h"
#include <stdbool.h>

// Get the currently active tier
uint8_t sf_tier_get_current(void);

// Get tier definition
const sf_tier_def_t* sf_tier_get_def(uint8_t tier_id);

// Get total number of defined tiers
uint8_t sf_tier_get_count(void);

// Check if player can unlock a tier
bool sf_tier_can_unlock(uint8_t tier_id);

// Unlock a tier
esp_err_t sf_tier_unlock(uint8_t tier_id);
