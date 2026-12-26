/**
 * @file
 * @brief Web page with the virtual pad and Wi-Fi settings. \n
 *        Strona WWW z wirtualnym padem i ustawieniami Wi-Fi.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Starts the web server. Call it after wifi_init(). \n
 *        Uruchamia serwer WWW. Wołać po wifi_init().
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t webpad_init(void);

/**
 * @brief Returns the buttons pressed on the page. \n
 *        Zwraca przyciski wciśnięte na stronie.
 *
 * Each call takes the next state from the queue, so the game also sees short taps.
 *
 * Każde wywołanie bierze z kolejki następny stan, więc gra widzi też krótkie dotknięcia.
 *
 * @return Button mask as in buttons_read(), 0 when the server is not running. \n
 *         Maska przycisków jak w buttons_read(), 0, gdy serwer nie działa.
 */
uint32_t webpad_buttons(void);

/**
 * @brief Returns the turning speed set with the stick on the page. \n
 *        Zwraca prędkość obrotu ustawioną gałką na stronie.
 *
 * Refers to the state returned by the last webpad_buttons() call.
 *
 * Dotyczy stanu zwróconego przez ostatnie wywołanie webpad_buttons().
 *
 * @param[out] speed From -100 (left) to 100 (right), 0 when the stick is not used. \n
 *                   Od -100 (w lewo) do 100 (w prawo), 0, gdy gałka nie jest używana.
 * @return           true when a finger is on the stick. \n
 *                   true, gdy palec jest na gałce.
 */
bool webpad_turn(int *speed);
