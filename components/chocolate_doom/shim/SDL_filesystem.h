/**
 * @file
 * @brief File paths: replacement of the SDL2 header. \n
 *        Ścieżki plików: zamiennik nagłówka SDL2.
 */

#pragma once

#include "SDL_stdinc.h"

/**
 * @brief Returns the directory for the configuration and saved games (on the SD card). \n
 *        Zwraca katalog na konfigurację i zapisy gry (na karcie SD).
 *
 * @param[in] org Not used. \n
 *                Nieużywane.
 * @param[in] app Not used. \n
 *                Nieużywane.
 * @return        Path ending with a slash, to be freed by the caller. \n
 *                Ścieżka zakończona ukośnikiem, zwalnia ją wołający.
 */
char *SDL_GetPrefPath(const char *org, const char *app);
