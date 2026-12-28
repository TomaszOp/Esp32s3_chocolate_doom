/**
 * @file
 * @brief Display chosen in config.h. \n
 *        Ekran wybrany w config.h.
 */

#pragma once

#include <stdint.h>
#include "config.h"
#include "esp_err.h"

/// @brief Width of the full picture drawn by the program, the same on every display. \n
/// Szerokość pełnego obrazu rysowanego przez program, taka sama na każdym ekranie.
#define SCREEN_WIDTH    320

/// @brief Height of the full picture drawn by the program, the same on every display. \n
/// Wysokość pełnego obrazu rysowanego przez program, taka sama na każdym ekranie.
#define SCREEN_HEIGHT   240

#if LCD_ROTATION == LCD_ROTATE_0 || LCD_ROTATION == LCD_ROTATE_180
/// @brief Display width after the rotation from LCD_ROTATION. \n
/// Szerokość ekranu po obrocie z LCD_ROTATION.
#define DISPLAY_WIDTH   LCD_WIDTH

/// @brief Display height after the rotation from LCD_ROTATION. \n
/// Wysokość ekranu po obrocie z LCD_ROTATION.
#define DISPLAY_HEIGHT  LCD_HEIGHT
#elif LCD_ROTATION == LCD_ROTATE_90 || LCD_ROTATION == LCD_ROTATE_270
#define DISPLAY_WIDTH   LCD_HEIGHT
#define DISPLAY_HEIGHT  LCD_WIDTH
#else
#error "Unknown LCD_ROTATION / Nieznany LCD_ROTATION"
#endif

#if LCD_SCALING
#if LCD_PICTURE_WIDTH > DISPLAY_WIDTH || LCD_PICTURE_HEIGHT > DISPLAY_HEIGHT
#error "LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT is larger than the display / jest wieksze niz ekran"
#endif
#elif DISPLAY_WIDTH != SCREEN_WIDTH || DISPLAY_HEIGHT != SCREEN_HEIGHT
#error "This display size or rotation needs LCD_SCALING 1 / Ten rozmiar lub obrot ekranu wymaga LCD_SCALING 1"
#endif

/// @brief Game picture width in pixels. \n
/// Szerokość obrazu gry w pikselach.
#define GAME_WIDTH      320

/// @brief Game picture height in pixels. \n
/// Wysokość obrazu gry w pikselach.
#define GAME_HEIGHT     200

/**
 * @brief Starts the display, clears it and creates the task that sends frames. \n
 *        Uruchamia ekran, czyści go i tworzy zadanie wysyłające klatki.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t lcd_init(void);

/**
 * @brief Shows a game frame in the middle of the display. \n
 *        Pokazuje klatkę gry na środku ekranu.
 *
 * The data is copied and a separate task on the other core sends it in the background. The function
 * waits only when the previous frame is still being sent.
 *
 * Dane są kopiowane, a wysyła je w tle osobne zadanie na drugim rdzeniu. Funkcja czeka tylko wtedy,
 * gdy poprzednia klatka jest jeszcze wysyłana.
 *
 * @param[in] pixels 320x200 picture, 8 bits per pixel. \n
 *                   Obraz 320x200, 8 bitów na piksel.
 */
void lcd_show(const uint8_t *pixels);

/**
 * @brief Sets the palette used from the next lcd_show() call. \n
 *        Ustawia paletę używaną od następnego wywołania lcd_show().
 *
 * @param[in] rgb 256 colors, 3 bytes (red, green, blue) each. \n
 *                256 kolorów po 3 bajty (czerwony, zielony, niebieski).
 */
void lcd_set_palette(const uint8_t *rgb);

/**
 * @brief Waits until the last picture has been sent to the display. \n
 *        Czeka, aż ostatni obraz trafi na ekran.
 */
void lcd_wait(void);

/**
 * @brief Converts a color to the format of lcd_show_lines(). \n
 *        Przelicza kolor na format funkcji lcd_show_lines().
 *
 * @param[in] r Red, 0-255. \n
 *              Czerwony, 0-255.
 * @param[in] g Green, 0-255. \n
 *              Zielony, 0-255.
 * @param[in] b Blue, 0-255. \n
 *              Niebieski, 0-255.
 * @return      RGB565, the higher byte first, as the display expects. \n
 *              RGB565, najpierw starszy bajt, tak jak oczekuje ekran.
 */
static inline uint16_t lcd_color(uint8_t r, uint8_t g, uint8_t b)
{
    return __builtin_bswap16((r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3);
}

/**
 * @brief Shows lines of a picture that covers the whole display. Returns when they have been sent.
 *        \n
 *        Pokazuje linie obrazu zajmującego cały ekran. Wraca po ich wysłaniu.
 *
 * @param[in] pixels SCREEN_WIDTH x SCREEN_HEIGHT colors from lcd_color(). \n
 *                   SCREEN_WIDTH x SCREEN_HEIGHT kolorów z lcd_color().
 * @param[in] top    First line, a multiple of 10. \n
 *                   Pierwsza linia, wielokrotność 10.
 * @param[in] height Number of lines, a multiple of 10. \n
 *                   Liczba linii, wielokrotność 10.
 */
void lcd_show_lines(const uint16_t *pixels, int top, int height);

/**
 * @brief Shows a picture in the pixels of the display, without scaling. Returns when it has been sent.
 *        \n
 *        Pokazuje obraz w pikselach ekranu, bez skalowania. Wraca po jego wysłaniu.
 *
 * @param[in] pixels DISPLAY_WIDTH x DISPLAY_HEIGHT colors from lcd_color(). \n
 *                   DISPLAY_WIDTH x DISPLAY_HEIGHT kolorów z lcd_color().
 */
void lcd_show_screen(const uint16_t *pixels);
