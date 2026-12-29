/**
 * @file
 * @brief Replaces text drawing of the textscreen library, see txt_main.h. \n
 *        Zastępuje pisanie po ekranie z biblioteki textscreen, patrz txt_main.h.
 *
 * None of these functions is called, because TXT_Init() returns 0.
 *
 * Żadna z tych funkcji nie jest wołana, bo TXT_Init() zwraca 0.
 */

#pragma once

/// @brief Sets the background color. \n
/// Ustawia kolor tła.
/// @param[in] color Color. \n
///                  Kolor.
/// @param[in] blinking Blinking text. \n
///                     Migający tekst.
static inline void TXT_BGColor(int color, int blinking)
{
}

/// @brief Sets the text color. \n
/// Ustawia kolor tekstu.
/// @param[in] color Color. \n
///                  Kolor.
static inline void TXT_FGColor(int color)
{
}

/// @brief Moves the cursor. \n
/// Przesuwa kursor.
/// @param[in] x Column. \n
///              Kolumna.
/// @param[in] y Row. \n
///              Wiersz.
static inline void TXT_GotoXY(int x, int y)
{
}

/// @brief Returns the cursor position. \n
/// Zwraca położenie kursora.
/// @param[out] x Column, always 0. \n
///               Kolumna, zawsze 0.
/// @param[out] y Row, always 0. \n
///               Wiersz, zawsze 0.
static inline void TXT_GetXY(int *x, int *y)
{
    *x = *y = 0;
}

/// @brief Writes a character. \n
/// Pisze znak.
/// @param[in] c Character. \n
///              Znak.
static inline void TXT_PutChar(int c)
{
}

/// @brief Writes a text. \n
/// Pisze tekst.
/// @param[in] text Text. \n
///                 Tekst.
static inline void TXT_Puts(const char *text)
{
}
