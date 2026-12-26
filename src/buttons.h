/**
 * @file
 * @brief Physical buttons connected to GPIO pins. \n
 *        Fizyczne przyciski podłączone do pinów GPIO.
 */

#pragma once

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Configures the button pins and warns about pins that are low at startup. \n
 *        Konfiguruje piny przycisków i ostrzega o pinach w stanie niskim przy starcie.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t buttons_init(void);

/**
 * @brief Reads the buttons and filters out contact bounce. \n
 *        Odczytuje przyciski i odfiltrowuje drgania styków.
 *
 * @return Mask of pressed buttons, bit n = button n of the PORT_BTN list in game_port.h. \n
 *         Maska wciśniętych przycisków, bit n = przycisk n z listy PORT_BTN w game_port.h.
 */
uint32_t buttons_read(void);
