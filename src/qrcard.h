/**
 * @file
 * @brief Start card of the multiloader: QR code with the address of the web pad. \n
 *        Karta startowa programu multiloader: kod QR z adresem strony z padem.
 */

#pragma once

#include <stdbool.h>
#include "esp_err.h"

/**
 * @brief Prepares the card. Call it after lcd_init(). \n
 *        Przygotowuje kartę. Wołać po lcd_init().
 *
 * @return ESP_OK or ESP_ERR_NO_MEM. \n
 *         ESP_OK albo ESP_ERR_NO_MEM.
 */
esp_err_t qrcard_init(void);

/**
 * @brief Shows the card with the current address, or a message while Wi-Fi is connecting. \n
 *        Pokazuje kartę z bieżącym adresem albo komunikat, gdy Wi-Fi się łączy.
 *
 * Call it regularly, because the address changes with the network. \n
 * Wołać regularnie, bo adres zmienia się razem z siecią.
 *
 * @param[in] redraw true = always draw, false = only when the network has changed. \n
 *                   true = rysuj zawsze, false = tylko po zmianie sieci.
 */
void qrcard_show(bool redraw);

/**
 * @brief Clears the parts of the display that the game cards do not cover. \n
 *        Czyści części ekranu, których nie zakrywają karty z grami.
 */
void qrcard_hide(void);
