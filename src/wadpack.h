/**
 * @file
 * @brief Selection of the WAD lumps that go to flash memory. \n
 *        Wybór lumpów WAD-u, które trafiają do pamięci flash.
 */

#pragma once

#include <stdint.h>
#include "wad.h"

/// @brief Offset value that means the lump stays on the card. \n
/// Wartość położenia oznaczająca, że lump zostaje na karcie.
#define WADPACK_ON_CARD     UINT32_MAX

/// @brief Lump alignment in flash, in bytes. \n
/// Wyrównanie lumpów we flash, w bajtach.
#define WADPACK_ALIGN       32

/**
 * @brief Plans the position of every lump in flash. \n
 *        Planuje położenie każdego lumpa we flash.
 *
 * Sprites, textures and floors come first, then the remaining lumps from the smallest. Level data
 * stays on the card.
 *
 * Najpierw idą duszki, tekstury i podłogi, potem pozostałe lumpy od najmniejszych. Dane poziomów
 * zostają na karcie.
 *
 * @param[in] lumps    WAD directory. \n
 *                     Katalog WAD-u.
 * @param[in] count    Number of lumps. \n
 *                     Liczba lumpów.
 * @param[in] capacity Available space in bytes. \n
 *                     Dostępne miejsce w bajtach.
 * @param[out] offsets Position of each lump or WADPACK_ON_CARD. \n
 *                     Położenie każdego lumpa albo WADPACK_ON_CARD.
 * @return             Number of bytes used, never more than capacity. \n
 *                     Liczba zajętych bajtów, nigdy więcej niż capacity.
 */
uint32_t wadpack_plan(const wad_lump_t *lumps, int count, uint32_t capacity, uint32_t *offsets);
