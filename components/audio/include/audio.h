/**
 * Audio Component
 *
 * PCM5101 DAC via I2S for sound effects.
 */

#pragma once

#include <stdbool.h>
#include "esp_err.h"

/**
 * Initialize audio hardware (I2S + PCM5101)
 */
esp_err_t audio_init(void);

/**
 * Play startup jingle
 */
void audio_play_startup(void);

/**
 * Play creature catch sound (varies by rarity)
 */
void audio_play_catch(uint8_t rarity);

/**
 * Play UI click/tap sound
 */
void audio_play_click(void);

/**
 * Play error/fail sound
 */
void audio_play_error(void);

/**
 * Set volume (0-100)
 */
void audio_set_volume(uint8_t volume);

/**
 * Get current volume
 */
uint8_t audio_get_volume(void);

/**
 * Mute/unmute
 */
void audio_set_mute(bool mute);
