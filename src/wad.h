/**
 * @file
 * @brief Reading a WAD file before the game engine starts. \n
 *        Odczyt pliku WAD, zanim ruszy silnik gry.
 */

#pragma once

#include <stdint.h>
#include "esp_err.h"

/// @brief Directory entry of one lump, in the same layout as in the file. \n
/// Wpis katalogu dla jednego lumpa, w takim samym układzie jak w pliku.
typedef struct {
    /// @brief Position of the data in the file. \n
    /// Położenie danych w pliku.
    int32_t position;
    /// @brief Data size in bytes. \n
    /// Rozmiar danych w bajtach.
    int32_t size;
    /// @brief Lump name, without the terminating zero when it has 8 characters. \n
    /// Nazwa lumpa, bez kończącego zera, gdy ma 8 znaków.
    char name[8];
} wad_lump_t;

/// @brief Open WAD file. \n
/// Otwarty plik WAD.
typedef struct {
    /// @brief File descriptor. \n
    /// Deskryptor pliku.
    int fd;
    /// @brief Number of lumps. \n
    /// Liczba lumpów.
    int32_t num_lumps;
    /// @brief Lump directory (PSRAM). \n
    /// Katalog lumpów (PSRAM).
    wad_lump_t *lumps;
} wad_t;

/**
 * @brief Opens a WAD file and reads its directory. \n
 *        Otwiera plik WAD i wczytuje jego katalog.
 *
 * @param[out] wad Description to fill in. \n
 *                 Opis do wypełnienia.
 * @param[in] path File path. \n
 *                 Ścieżka do pliku.
 * @return         ESP_OK or an error code. After an error the file is already closed. \n
 *                 ESP_OK albo kod błędu. Po błędzie plik jest już zamknięty.
 */
esp_err_t wad_open(wad_t *wad, const char *path);

/**
 * @brief Closes the file and frees the directory. \n
 *        Zamyka plik i zwalnia katalog.
 *
 * @param[in,out] wad Open WAD file. \n
 *                    Otwarty plik WAD.
 */
void wad_close(wad_t *wad);

/**
 * @brief Finds a lump by name. The last one with that name wins. \n
 *        Szuka lumpa po nazwie. Liczy się ostatni o tej nazwie.
 *
 * @param[in] wad  Open WAD file. \n
 *                 Otwarty plik WAD.
 * @param[in] name Lump name, letter case does not matter. \n
 *                 Nazwa lumpa, wielkość liter nie ma znaczenia.
 * @return         Directory entry or NULL. \n
 *                 Wpis katalogu albo NULL.
 */
const wad_lump_t *wad_find(const wad_t *wad, const char *name);

/**
 * @brief Reads the whole lump. \n
 *        Wczytuje cały lump.
 *
 * @param[in] wad   Open WAD file. \n
 *                  Otwarty plik WAD.
 * @param[in] lump  Directory entry. \n
 *                  Wpis katalogu.
 * @param[out] dest Buffer for at least lump->size bytes. \n
 *                  Bufor na co najmniej lump->size bajtów.
 * @return          ESP_OK or ESP_FAIL. \n
 *                  ESP_OK albo ESP_FAIL.
 */
esp_err_t wad_read(const wad_t *wad, const wad_lump_t *lump, void *dest);
