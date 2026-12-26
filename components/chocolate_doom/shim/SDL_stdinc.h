/**
 * @file
 * @brief Basic SDL2 types and functions: only what the compiled engine files use. \n
 *        Podstawowe typy i funkcje SDL2: tylko to, czego używają kompilowane pliki silnika.
 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/// @brief Unsigned 8-bit number. \n
/// Liczba 8-bitowa bez znaku.
typedef uint8_t Uint8;

/// @brief Unsigned 16-bit number. \n
/// Liczba 16-bitowa bez znaku.
typedef uint16_t Uint16;

/// @brief Unsigned 32-bit number. \n
/// Liczba 32-bitowa bez znaku.
typedef uint32_t Uint32;

/// @brief Sorting, as qsort(). \n
/// Sortowanie, jak qsort().
#define SDL_qsort   qsort

/// @brief Freeing memory, as free(). \n
/// Zwalnianie pamięci, jak free().
#define SDL_free    free
