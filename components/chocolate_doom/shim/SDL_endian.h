/**
 * @file
 * @brief Byte order: replacement of the SDL2 header. The ESP32-S3 is little-endian. \n
 *        Kolejność bajtów: zamiennik nagłówka SDL2. ESP32-S3 ma młodszy bajt jako pierwszy
 *        (little-endian).
 */

#pragma once

#include "SDL_stdinc.h"

/// @brief Means: least significant byte first. \n
/// Oznacza: młodszy bajt jako pierwszy.
#define SDL_LIL_ENDIAN  1234

/// @brief Means: most significant byte first. \n
/// Oznacza: starszy bajt jako pierwszy.
#define SDL_BIG_ENDIAN  4321

/// @brief Byte order of the processor. \n
/// Kolejność bajtów procesora.
#define SDL_BYTEORDER   SDL_LIL_ENDIAN

/// @brief Converts a 16-bit little-endian value to the processor order (no change). \n
/// Zamienia 16-bitową wartość little-endian na kolejność procesora (bez zmian).
#define SDL_SwapLE16(x) ((Uint16)(x))

/// @brief Converts a 32-bit little-endian value to the processor order (no change). \n
/// Zamienia 32-bitową wartość little-endian na kolejność procesora (bez zmian).
#define SDL_SwapLE32(x) ((Uint32)(x))

/// @brief Converts a 16-bit big-endian value to the processor order. \n
/// Zamienia 16-bitową wartość big-endian na kolejność procesora.
#define SDL_SwapBE16(x) __builtin_bswap16(x)

/// @brief Converts a 32-bit big-endian value to the processor order. \n
/// Zamienia 32-bitową wartość big-endian na kolejność procesora.
#define SDL_SwapBE32(x) __builtin_bswap32(x)
