/**
 * @file
 * @brief Text on the display for the multiloader menu. \n
 *        Napisy na ekranie dla menu programu multiloader.
 */

#pragma once

#include <stdint.h>

/// @brief Height of a text line in pixels. \n
/// Wysokość linii tekstu w pikselach.
#define TEXT_HEIGHT     16

/**
 * @brief Draws a centered line of text on a black background. \n
 *        Rysuje wyśrodkowaną linię tekstu na czarnym tle.
 *
 * @param[out] canvas  Picture for lcd_show_lines() or lcd_show_screen(). \n
 *                     Obraz dla lcd_show_lines() albo lcd_show_screen().
 * @param[in] width    Picture width in pixels. \n
 *                     Szerokość obrazu w pikselach.
 * @param[in] height   Picture height in pixels. \n
 *                     Wysokość obrazu w pikselach.
 * @param[in] center_x Middle of the text in pixels. \n
 *                     Środek napisu w pikselach.
 * @param[in] y        Top edge of the text in pixels. \n
 *                     Górna krawędź napisu w pikselach.
 * @param[in] text     Text in UTF-8: ASCII and letters of the languages from src/lang, others are shown as '?'. \n
 *                     Napis w UTF-8: ASCII i litery języków z src/lang, inne są pokazywane jako '?'.
 * @param[in] rgb      Color, 0xRRGGBB. \n
 *                     Kolor, 0xRRGGBB.
 */
void text_draw(uint16_t *canvas, int width, int height, int center_x, int y, const char *text, uint32_t rgb);
