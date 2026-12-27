/**
 * @file
 * @brief Sound output through the chip chosen in config.h. \n
 *        Wyjście dźwięku przez układ wybrany w config.h.
 */

#pragma once

#include "esp_err.h"

/**
 * @brief Starts I2S and the task that takes sound from the game. \n
 *        Uruchamia I2S i zadanie, które pobiera dźwięk z gry.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t audio_init(void);
