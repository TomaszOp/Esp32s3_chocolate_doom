/**
 * @file
 * @brief Title picture of a game, read from its WAD. \n
 *        Obraz tytułowy gry, wczytywany z jej pliku WAD.
 */

#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "wad.h"

/// @brief Palette size: 256 colors, 3 bytes each. \n
/// Rozmiar palety: 256 kolorów po 3 bajty.
#define TITLE_PALETTE_SIZE  768

/**
 * @brief Reads the title picture and its palette. \n
 *        Wczytuje obraz tytułowy i jego paletę.
 *
 * Hexen and Heretic keep the picture as raw pixels, Doom in its column format, also used by Strife. \n
 * Hexen i Heretic trzymają obraz jako same piksele, a Doom w swoim formacie kolumnowym, którego używa też Strife.
 *
 * @param[in] wad      Open WAD file. \n
 *                     Otwarty plik WAD.
 * @param[out] pixels  Frame of GAME_WIDTH x GAME_HEIGHT pixels. \n
 *                     Klatka GAME_WIDTH x GAME_HEIGHT pikseli.
 * @param[out] palette TITLE_PALETTE_SIZE bytes: red, green and blue of each color. \n
 *                     TITLE_PALETTE_SIZE bajtów: czerwony, zielony i niebieski każdego koloru.
 * @return             ESP_OK or an error code. \n
 *                     ESP_OK albo kod błędu.
 */
esp_err_t title_load(const wad_t *wad, uint8_t *pixels, uint8_t *palette);
