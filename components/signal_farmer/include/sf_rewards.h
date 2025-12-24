#pragma once
#include "sf_types.h"
#include "fingerprint.h"

// Calculate reward for a scanned device
sf_reward_t sf_calculate_reward(const device_fingerprint_t *fp, int8_t rssi);

// Determine rarity from device features
sf_rarity_t sf_get_rarity(const fingerprint_features_t *features);

// Apply reward to game state
void sf_apply_reward(const sf_reward_t *reward);

// Get cycles per second rate (for display)
float sf_get_cycles_per_second(void);
