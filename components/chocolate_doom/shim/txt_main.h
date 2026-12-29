/**
 * @file
 * @brief Replaces the text screen library of the engine (textscreen). \n
 *        Zastępuje bibliotekę ekranu tekstowego silnika (textscreen).
 *
 * Heretic and Strife can show a PC text screen while starting. Here TXT_Init() reports that there is no such
 * screen, the game skips it, and the title picture with the progress bar is shown instead (main.c).
 *
 * Heretic i Strife mogą pokazać przy starcie ekran tekstowy PC. Tutaj TXT_Init() zgłasza, że takiego ekranu nie
 * ma, więc gra go pomija, a zamiast niego widać obraz tytułowy z paskiem postępu (main.c).
 */

#pragma once

#include <stddef.h>

/// @brief Text screen colors used by Heretic and Strife. \n
/// Kolory ekranu tekstowego używane przez Heretica i Strife.
enum
{
    /// @brief Black. \n
    /// Czarny.
    TXT_COLOR_BLACK,
    /// @brief Blue. \n
    /// Niebieski.
    TXT_COLOR_BLUE,
    /// @brief Green. \n
    /// Zielony.
    TXT_COLOR_GREEN,
    /// @brief Cyan. \n
    /// Turkusowy.
    TXT_COLOR_CYAN,
    /// @brief Red. \n
    /// Czerwony.
    TXT_COLOR_RED,
    /// @brief Bright green. \n
    /// Jasnozielony.
    TXT_COLOR_BRIGHT_GREEN,
    /// @brief Yellow. \n
    /// Żółty.
    TXT_COLOR_YELLOW,
    /// @brief Bright white. \n
    /// Biały.
    TXT_COLOR_BRIGHT_WHITE
};

/// @brief Reports that there is no text screen. \n
/// Zgłasza, że nie ma ekranu tekstowego.
/// @return Always 0. \n
///         Zawsze 0.
static inline int TXT_Init(void)
{
    return 0;
}

/// @brief Closes the text screen. Never called, because TXT_Init() returns 0. \n
/// Zamyka ekran tekstowy. Nigdy niewołana, bo TXT_Init() zwraca 0.
static inline void TXT_Shutdown(void)
{
}

/// @brief Returns the screen contents. Never called. \n
/// Zwraca zawartość ekranu. Nigdy niewołana.
/// @return Always NULL. \n
///         Zawsze NULL.
static inline unsigned char *TXT_GetScreenData(void)
{
    return NULL;
}

/// @brief Refreshes the screen. Never called. \n
/// Odświeża ekran. Nigdy niewołana.
static inline void TXT_UpdateScreen(void)
{
}

/// @brief Reads a key. Never called. \n
/// Czyta klawisz. Nigdy niewołana.
/// @return Always -1, no key. \n
///         Zawsze -1, brak klawisza.
static inline int TXT_GetChar(void)
{
    return -1;
}
