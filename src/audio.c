/**
 * @file
 * @brief Tasks that mix sound and music and send them to the amplifier or codec (core 1). \n
 *        Zadania, które miksują dźwięk z muzyką i wysyłają je do wzmacniacza lub kodeka (rdzeń 1).
 */

#include "audio.h"

#include "config.h"
#include "esp_heap_caps.h"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/semphr.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "game_port.h"
#if SOUND_DRIVER == SOUND_ES8311
#include "es8311.h"
#endif

/// @brief Samples computed at a time, about 12 ms. \n
/// Liczba próbek liczonych naraz, ok. 12 ms.
#define BLOCK_SAMPLES   256

/// @brief Supply of computed music in blocks, about 190 ms. It lets music give way to the display
/// task. \n
/// Zapas policzonej muzyki w blokach, ok. 190 ms. Pozwala jej ustępować zadaniu ekranu.
#define MUSIC_BLOCKS    16

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "audio";

/// @brief I2S output channel. \n
/// Kanał wyjściowy I2S.
static i2s_chan_handle_t channel;

/// @brief Lock between the game and the sound effects mixer. \n
/// Blokada między grą a mikserem efektów.
static SemaphoreHandle_t lock;

/// @brief Lock between the game and the music task, recursive. \n
/// Blokada między grą a zadaniem muzyki, rekurencyjna.
static SemaphoreHandle_t music_lock;

/// @brief Music computed in advance (PSRAM), NULL when music is off. \n
/// Muzyka policzona na zapas (PSRAM), NULL, gdy muzyki nie ma.
static StreamBufferHandle_t music;

void port_sound_lock(void)
{
    if (lock) {
        xSemaphoreTake(lock, portMAX_DELAY);
    }
}

void port_sound_unlock(void)
{
    if (lock) {
        xSemaphoreGive(lock);
    }
}

bool port_music_enabled(void)
{
    return MUSIC_ENABLED && music_lock;
}

void port_music_lock(void)
{
    if (music_lock) {
        xSemaphoreTakeRecursive(music_lock, portMAX_DELAY);
    }
}

void port_music_unlock(void)
{
    if (music_lock) {
        xSemaphoreGiveRecursive(music_lock);
    }
}

/**
 * @brief Task that computes music in advance. \n
 *        Zadanie, które liczy muzykę na zapas.
 *
 * @param[in] arg Not used. \n
 *                Nieużywane.
 */
static void music_task(void *arg)
{
    static int16_t block[BLOCK_SAMPLES];

    while (true) {
        game_music_render(block, BLOCK_SAMPLES);
        xStreamBufferSend(music, block, sizeof(block), portMAX_DELAY);
    }
}

void port_music_start(void)
{
    StreamBufferHandle_t buffer = xStreamBufferCreateWithCaps(MUSIC_BLOCKS * BLOCK_SAMPLES * sizeof(int16_t), 1,
                                                              MALLOC_CAP_SPIRAM);
    if (!buffer) {
        ESP_LOGW(TAG, "Music disabled: out of memory");
        return;
    }
    music = buffer;
    // Ponizej zadania ekranu, zeby muzyka nie zabierala plynnosci.
    if (xTaskCreatePinnedToCore(music_task, "music", 4096, NULL, 4, NULL, 1) != pdPASS) {
        ESP_LOGW(TAG, "Music disabled: out of memory");
    }
}

/**
 * @brief Adds the ready music to a block of sound effects. \n
 *        Dodaje gotową muzykę do bloku efektów dźwiękowych.
 *
 * When there is not enough music, the rest of the block stays without it.
 *
 * Gdy muzyki jest za mało, reszta bloku zostaje bez niej.
 *
 * @param[in,out] out BLOCK_SAMPLES mono samples. \n
 *                    BLOCK_SAMPLES próbek mono.
 */
static void add_music(int16_t *out)
{
    static int16_t block[BLOCK_SAMPLES];
    size_t count = xStreamBufferReceive(music, block, sizeof(block), 0) / sizeof(int16_t);

    for (size_t i = 0; i < count; i++) {
        int sum = out[i] + block[i];
        out[i] = sum > INT16_MAX ? INT16_MAX : sum < INT16_MIN ? INT16_MIN : sum;
    }
}

/**
 * @brief Task that mixes sound, sets the volume and sends the result to I2S. \n
 *        Zadanie, które miksuje dźwięk, ustawia głośność i wysyła wynik do I2S.
 *
 * @param[in] arg Not used. \n
 *                Nieużywane.
 */
static void audio_task(void *arg)
{
    static int16_t mono[BLOCK_SAMPLES];
    static int16_t stereo[BLOCK_SAMPLES * 2];

    while (true) {
        game_sound_mix(mono, BLOCK_SAMPLES);
        if (music) {
            add_music(mono);
        }
        for (int i = 0; i < BLOCK_SAMPLES; i++) {
            int16_t sample = mono[i] * SOUND_VOLUME / 100;
            stereo[i * 2] = sample;
            stereo[i * 2 + 1] = sample;
        }
        size_t written;
        i2s_channel_write(channel, stereo, sizeof(stereo), &written, portMAX_DELAY);
    }
}

esp_err_t audio_init(void)
{
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    chan.dma_desc_num = 4;
    chan.dma_frame_num = BLOCK_SAMPLES;
    chan.auto_clear = true;     // cisza zamiast powtarzania, gdy zabraknie danych
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan, &channel, NULL), TAG, "I2S channel");

    const i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(GAME_SOUND_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
#if SOUND_DRIVER == SOUND_ES8311
            .mclk = I2S_PIN_MCLK,
#else
            .mclk = I2S_GPIO_UNUSED,
#endif
            .bclk = I2S_PIN_BCLK,
            .ws = I2S_PIN_LRC,
            .dout = I2S_PIN_DIN,
            .din = I2S_GPIO_UNUSED,
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(channel, &std), TAG, "I2S mode");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(channel), TAG, "I2S start");
#if SOUND_DRIVER == SOUND_ES8311
    ESP_RETURN_ON_ERROR(es8311_start(), TAG, "ES8311");
#endif

    lock = xSemaphoreCreateMutex();
    music_lock = xSemaphoreCreateRecursiveMutex();
    ESP_RETURN_ON_FALSE(lock && music_lock, ESP_ERR_NO_MEM, TAG, "mutex");
    ESP_RETURN_ON_FALSE(xTaskCreatePinnedToCore(audio_task, "audio", 4096, NULL, 10, NULL, 1) == pdPASS,
                        ESP_ERR_NO_MEM, TAG, "audio task");
    return ESP_OK;
}
