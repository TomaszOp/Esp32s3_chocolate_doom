/**
 * @file
 * @brief Flash slot for the program of the selected game, used by the multiloader. \n
 *        Miejsce we flash na program wybranej gry, używane przez multiloader.
 */

#pragma once

#include "esp_err.h"

/**
 * @brief Prepares the program of a game. Copies it from the card only when the slot holds another
 *        one. \n
 *        Przygotowuje program gry. Kopiuje go z karty tylko wtedy, gdy we flash jest inny.
 *
 * @param[in] path     Path of the program file (.bin). \n
 *                     Ścieżka do pliku programu (.bin).
 * @param[in] progress Function that receives the copying progress, 0-100. Not called when nothing is
 *                     copied. \n
 *                     Funkcja, która dostaje postęp kopiowania, 0-100. Nie jest wołana, gdy nic nie
 *                     jest kopiowane.
 * @return             ESP_OK, ESP_ERR_INVALID_RESPONSE when the file is damaged or is not a program,
 *                     or another error code. \n
 *                     ESP_OK, ESP_ERR_INVALID_RESPONSE, gdy plik jest uszkodzony albo nie jest
 *                     programem, albo inny kod błędu.
 */
esp_err_t slot_load(const char *path, void (*progress)(int percent));

/**
 * @brief Restarts the device and runs the program from the slot. Returns only after an error. \n
 *        Restartuje urządzenie i uruchamia program z tego miejsca. Wraca tylko po błędzie.
 *
 * The program runs once. After the next restart the menu comes back. \n
 * Program działa jeden raz. Po następnym restarcie wraca menu.
 *
 * @return Error code. \n
 *         Kod błędu.
 */
esp_err_t slot_start(void);
