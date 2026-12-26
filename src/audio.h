/**
 * @file
 * @brief Sound output through the MAX98357 amplifier. \n
 *        Wyjście dźwięku przez wzmacniacz MAX98357.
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
