/**
 * @file
 * @brief Copy of the graphics and sounds from the WAD in the "wad" flash partition. \n
 *        Kopia grafiki i dźwięków z WAD-u w partycji "wad" pamięci flash.
 */

#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "wad.h"

/**
 * @brief Checks the copy, creates it again if needed and maps it into memory. \n
 *        Sprawdza kopię, w razie potrzeby tworzy ją od nowa i mapuje do pamięci.
 *
 * Copying takes about 1-3 minutes and happens only once for a given WAD.
 *
 * Kopiowanie trwa około 1-3 minut i dla danego WAD-u odbywa się tylko raz.
 *
 * @param[in] wad      Open WAD file. \n
 *                     Otwarty plik WAD.
 * @param[in] progress Function that receives the progress in percent. \n
 *                     Funkcja, która dostaje postęp w procentach.
 * @return             ESP_OK or an error code. \n
 *                     ESP_OK albo kod błędu.
 */
esp_err_t wadflash_init(const wad_t *wad, void (*progress)(int percent));

/**
 * @brief Returns the address of a lump in flash. \n
 *        Zwraca adres lumpa we flash.
 *
 * @param[in] lump Lump number. \n
 *                 Numer lumpa.
 * @return         Data address or NULL when the lump is only on the card. \n
 *                 Adres danych albo NULL, gdy lump jest tylko na karcie.
 */
const uint8_t *wadflash_lump(int lump);
