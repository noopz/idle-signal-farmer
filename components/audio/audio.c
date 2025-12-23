/**
 * Audio Implementation
 *
 * I2S output to PCM5101 DAC with simple waveform synthesis.
 */

#include "audio.h"
#include "hardware_config.h"

#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "driver/i2s_std.h"

static const char *TAG = "audio";

static i2s_chan_handle_t s_tx_handle = NULL;
static uint8_t s_volume = 70;  // 0-100
static bool s_muted = false;
static bool s_initialized = false;

// Sample buffer for synthesis - MUST be in DMA-capable memory
#define SAMPLE_RATE 44100
#define SAMPLE_BUFFER_SIZE 4096
static int16_t *s_sample_buffer = NULL;  // Will be allocated in DMA memory

/**
 * Generate a simple tone
 */
static void generate_tone(int16_t *buffer, size_t samples, float freq, float duration_sec, float volume)
{
    size_t num_samples = (size_t)(duration_sec * SAMPLE_RATE);
    if (num_samples > samples) num_samples = samples;

    float amplitude = 32767.0f * volume * ((float)s_volume / 100.0f);

    for (size_t i = 0; i < num_samples; i++) {
        float t = (float)i / SAMPLE_RATE;
        float envelope = 1.0f;

        // Simple ADSR-like envelope
        float attack = 0.01f;
        float decay = 0.1f;
        float sustain = 0.6f;
        float release_start = duration_sec - 0.05f;

        if (t < attack) {
            envelope = t / attack;
        } else if (t < attack + decay) {
            envelope = 1.0f - ((1.0f - sustain) * (t - attack) / decay);
        } else if (t > release_start) {
            envelope = sustain * (1.0f - (t - release_start) / 0.05f);
        } else {
            envelope = sustain;
        }

        float sample = sinf(2.0f * M_PI * freq * t) * amplitude * envelope;
        buffer[i * 2] = (int16_t)sample;      // Left channel
        buffer[i * 2 + 1] = (int16_t)sample;  // Right channel
    }

    // Fill rest with silence
    for (size_t i = num_samples; i < samples / 2; i++) {
        buffer[i * 2] = 0;
        buffer[i * 2 + 1] = 0;
    }
}

/**
 * Play samples from buffer
 */
static void play_buffer(int16_t *buffer, size_t samples)
{
    if (s_muted || !s_tx_handle) return;

    size_t bytes_written;
    i2s_channel_write(s_tx_handle, buffer, samples * sizeof(int16_t) * 2, &bytes_written, portMAX_DELAY);
}

esp_err_t audio_init(void)
{
    ESP_LOGI(TAG, "Initializing audio (I2S -> PCM5101)...");

    // Allocate sample buffer in DMA-capable internal memory
    s_sample_buffer = heap_caps_malloc(SAMPLE_BUFFER_SIZE * sizeof(int16_t),
                                        MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!s_sample_buffer) {
        ESP_LOGE(TAG, "Failed to allocate DMA buffer");
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "DMA buffer allocated: %d bytes", SAMPLE_BUFFER_SIZE * sizeof(int16_t));

    // Configure I2S channel
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &s_tx_handle, NULL));

    // Configure I2S standard mode
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = AUDIO_BCK_PIN,
            .ws = AUDIO_LRCK_PIN,
            .dout = AUDIO_DIN_PIN,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_tx_handle, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(s_tx_handle));

    s_initialized = true;
    ESP_LOGI(TAG, "Audio initialized");
    return ESP_OK;
}

void audio_play_startup(void)
{
    if (!s_initialized) return;
    ESP_LOGI(TAG, "Playing startup sound");

    // Three-note ascending arpeggio (C5 -> E5 -> G5)
    generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 523.25f, 0.15f, 0.5f);  // C5
    play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));

    generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 659.25f, 0.15f, 0.5f);  // E5
    play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));

    generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 783.99f, 0.25f, 0.6f);  // G5
    play_buffer(s_sample_buffer, (size_t)(0.25f * SAMPLE_RATE));
}

void audio_play_catch(uint8_t rarity)
{
    if (!s_initialized) return;
    ESP_LOGI(TAG, "Playing catch sound (rarity %d)", rarity);

    // Different sound based on rarity
    float base_freq = 440.0f;  // A4
    float duration = 0.2f;
    float volume = 0.5f;

    switch (rarity) {
        case 1:  // Common - simple beep
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, base_freq, duration, volume);
            play_buffer(s_sample_buffer, (size_t)(duration * SAMPLE_RATE));
            break;

        case 2:  // Uncommon - two notes
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, base_freq, 0.1f, volume);
            play_buffer(s_sample_buffer, (size_t)(0.1f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, base_freq * 1.25f, 0.15f, volume);
            play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));
            break;

        case 3:  // Rare - three ascending notes
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, base_freq, 0.1f, volume);
            play_buffer(s_sample_buffer, (size_t)(0.1f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, base_freq * 1.25f, 0.1f, volume);
            play_buffer(s_sample_buffer, (size_t)(0.1f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, base_freq * 1.5f, 0.2f, volume);
            play_buffer(s_sample_buffer, (size_t)(0.2f * SAMPLE_RATE));
            break;

        case 4:  // Epic - fanfare
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 523.25f, 0.1f, 0.6f);  // C5
            play_buffer(s_sample_buffer, (size_t)(0.1f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 659.25f, 0.1f, 0.6f);  // E5
            play_buffer(s_sample_buffer, (size_t)(0.1f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 783.99f, 0.1f, 0.6f);  // G5
            play_buffer(s_sample_buffer, (size_t)(0.1f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 1046.50f, 0.3f, 0.7f); // C6
            play_buffer(s_sample_buffer, (size_t)(0.3f * SAMPLE_RATE));
            break;

        case 5:  // Legendary - epic fanfare with harmony
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 392.00f, 0.15f, 0.6f); // G4
            play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 523.25f, 0.15f, 0.6f); // C5
            play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 659.25f, 0.15f, 0.7f); // E5
            play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 783.99f, 0.15f, 0.7f); // G5
            play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 1046.50f, 0.5f, 0.8f); // C6
            play_buffer(s_sample_buffer, (size_t)(0.5f * SAMPLE_RATE));
            break;

        default:
            generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, base_freq, duration, volume);
            play_buffer(s_sample_buffer, (size_t)(duration * SAMPLE_RATE));
            break;
    }
}

void audio_play_click(void)
{
    if (!s_initialized) return;
    generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 1000.0f, 0.02f, 0.3f);
    play_buffer(s_sample_buffer, (size_t)(0.02f * SAMPLE_RATE));
}

void audio_play_error(void)
{
    if (!s_initialized) return;
    generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 200.0f, 0.15f, 0.5f);
    play_buffer(s_sample_buffer, (size_t)(0.15f * SAMPLE_RATE));
    generate_tone(s_sample_buffer, SAMPLE_BUFFER_SIZE, 150.0f, 0.2f, 0.5f);
    play_buffer(s_sample_buffer, (size_t)(0.2f * SAMPLE_RATE));
}

void audio_set_volume(uint8_t volume)
{
    if (volume > 100) volume = 100;
    s_volume = volume;
    ESP_LOGI(TAG, "Volume set to %d%%", volume);
}

uint8_t audio_get_volume(void)
{
    return s_volume;
}

void audio_set_mute(bool mute)
{
    s_muted = mute;
    ESP_LOGI(TAG, "Audio %s", mute ? "muted" : "unmuted");
}
