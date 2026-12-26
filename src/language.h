/**
 * @file
 * @brief Texts in the language selected in config.h (WEB_LANGUAGE). \n
 *        Napisy w języku wybranym w config.h (WEB_LANGUAGE).
 */

#pragma once

#include <stddef.h>

/// @brief All texts of the language file in the JSON format. \n
/// Wszystkie napisy z pliku języka w formacie JSON.
extern const char language_json[];

/**
 * @brief Finds one text. \n
 *        Znajduje jeden napis.
 *
 * @param[in] key  Key from the language file. \n
 *                 Klucz z pliku języka.
 * @param[out] out Place for the text (UTF-8). When there is no such key, the key itself. \n
 *                 Miejsce na napis (UTF-8). Gdy nie ma takiego klucza, sam klucz.
 * @param[in] size Size of the place in bytes. \n
 *                 Rozmiar miejsca w bajtach.
 */
void language_text(const char *key, char *out, size_t size);
