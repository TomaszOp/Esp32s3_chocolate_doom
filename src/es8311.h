/**
 * @file
 * @brief ES8311 sound codec, used only for playback. \n
 *        Kodek dźwięku ES8311, używany tylko do odtwarzania.
 */

#pragma once

#include "esp_err.h"

/**
 * @brief Configures the codec through I2C and turns on the speaker amplifier. \n
 *        Konfiguruje kodek przez I2C i włącza wzmacniacz głośnika.
 *
 * I2S must already be running, because the codec needs its clocks: 16-bit samples and MCLK equal to
 * 256 x the sampling rate.
 *
 * I2S musi już działać, bo kodek potrzebuje jego zegarów: próbki 16-bitowe i MCLK równy
 * 256 x częstotliwość próbkowania.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t es8311_start(void);
