/**
 * @file
 * @brief Start card of the multiloader: QR code with the address of the web pad. \n
 *        Karta startowa programu multiloader: kod QR z adresem strony z padem.
 *
 * The card is drawn in the pixels of the display (DISPLAY_WIDTH x DISPLAY_HEIGHT), without the scaling
 * from LCD_SCALING. Thanks to this all modules of the code have the same size, the largest one that fits.
 *
 * Karta jest rysowana w pikselach ekranu (DISPLAY_WIDTH x DISPLAY_HEIGHT), bez skalowania z LCD_SCALING.
 * Dzięki temu wszystkie moduły kodu mają ten sam rozmiar, największy, jaki się mieści.
 */

#include "qrcard.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "language.h"
#include "lcd.h"
#include "qr.h"
#include "text.h"
#include "wifi.h"

/// @brief Width of the white margin around the code, in modules. The QR standard requires 4. \n
/// Szerokość białego marginesu wokół kodu, w modułach. Standard QR wymaga 4.
#define MARGIN          4

/// @brief Side of the code with the margin, in modules. \n
/// Bok kodu z marginesem, w modułach.
#define BOX_MODULES     (QR_SIZE + 2 * MARGIN)

/// @brief Height of the place for a text line above and under the code. \n
/// Wysokość miejsca na linię tekstu nad kodem i pod nim.
#define LINE_HEIGHT     (TEXT_HEIGHT + 3)

/// @brief Height left for the code. \n
/// Wysokość, która zostaje na kod.
#define FREE_HEIGHT     (DISPLAY_HEIGHT - 2 * LINE_HEIGHT)

/// @brief Side of one module in pixels. \n
/// Bok jednego modułu w pikselach.
#define MODULE_PIXELS   ((DISPLAY_WIDTH < FREE_HEIGHT ? DISPLAY_WIDTH : FREE_HEIGHT) / BOX_MODULES)

_Static_assert(MODULE_PIXELS >= 2, "The display is too small for the QR code, set MULTILOADER_QR_CARD to false");

/// @brief Side of the code with the margin, in pixels. \n
/// Bok kodu z marginesem, w pikselach.
#define BOX_PIXELS      (MODULE_PIXELS * BOX_MODULES)

/// @brief Left edge of the white box. \n
/// Lewa krawędź białego pola.
#define BOX_X           ((DISPLAY_WIDTH - BOX_PIXELS) / 2)

/// @brief Top edge of the white box. \n
/// Górna krawędź białego pola.
#define BOX_Y           ((DISPLAY_HEIGHT - BOX_PIXELS) / 2)

/// @brief Color of the address. \n
/// Kolor adresu.
#define COLOR_ADDRESS   0xFFC83C

/// @brief Color of other texts and of the arrows. \n
/// Kolor pozostałych napisów i strzałek.
#define COLOR_TEXT      0xA0A0A0

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "qrcard";

/// @brief Picture being drawn, DISPLAY_WIDTH x DISPLAY_HEIGHT (PSRAM). \n
/// Rysowany obraz, DISPLAY_WIDTH x DISPLAY_HEIGHT (PSRAM).
static uint16_t *canvas;

/**
 * @brief Fills a rectangle with one color. \n
 *        Wypełnia prostokąt jednym kolorem.
 *
 * @param[in] x      Left edge. \n
 *                   Lewa krawędź.
 * @param[in] y      Top edge. \n
 *                   Górna krawędź.
 * @param[in] width  Width in pixels. \n
 *                   Szerokość w pikselach.
 * @param[in] height Height in pixels. \n
 *                   Wysokość w pikselach.
 * @param[in] rgb    Color, 0xRRGGBB. \n
 *                   Kolor, 0xRRGGBB.
 */
static void fill(int x, int y, int width, int height, uint32_t rgb)
{
    const uint16_t color = lcd_color(rgb >> 16, rgb >> 8, rgb);

    for (int row = y; row < y + height; row++) {
        for (int col = x; col < x + width; col++) {
            canvas[row * DISPLAY_WIDTH + col] = color;
        }
    }
}

/**
 * @brief Draws a centered line of text. \n
 *        Rysuje wyśrodkowaną linię tekstu.
 *
 * @param[in] y    Top edge. \n
 *                 Górna krawędź.
 * @param[in] text Text. \n
 *                 Napis.
 * @param[in] rgb  Color, 0xRRGGBB. \n
 *                 Kolor, 0xRRGGBB.
 */
static void draw_text(int y, const char *text, uint32_t rgb)
{
    text_draw(canvas, DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_WIDTH / 2, y, text, rgb);
}

/**
 * @brief Draws the QR code on a white box in the middle of the display. \n
 *        Rysuje kod QR na białym polu na środku ekranu.
 *
 * @param[in] address Address of the page. \n
 *                    Adres strony.
 */
static void draw_code(const char *address)
{
    bool modules[QR_SIZE][QR_SIZE];

    if (!qr_encode(address, modules)) {
        return;
    }
    fill(BOX_X, BOX_Y, BOX_PIXELS, BOX_PIXELS, 0xFFFFFF);
    for (int y = 0; y < QR_SIZE; y++) {
        for (int x = 0; x < QR_SIZE; x++) {
            if (modules[y][x]) {
                fill(BOX_X + (x + MARGIN) * MODULE_PIXELS, BOX_Y + (y + MARGIN) * MODULE_PIXELS,
                     MODULE_PIXELS, MODULE_PIXELS, 0);
            }
        }
    }
}

esp_err_t qrcard_init(void)
{
    canvas = heap_caps_malloc(DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(*canvas), MALLOC_CAP_SPIRAM);
    return canvas ? ESP_OK : ESP_ERR_NO_MEM;
}

void qrcard_show(bool redraw)
{
    static wifi_state_t shown;
    const int bottom = BOX_Y + BOX_PIXELS + LINE_HEIGHT - TEXT_HEIGHT;
    wifi_state_t state;
    char text[80];

    wifi_get_state(&state);
    if (!redraw && state.status == shown.status && strcmp(state.ip, shown.ip) == 0
        && strcmp(state.ssid, shown.ssid) == 0) {
        return;
    }
    shown = state;

    memset(canvas, 0, DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(*canvas));
    snprintf(text, sizeof(text), "Wi-Fi: %s", state.ssid);
    draw_text(BOX_Y - LINE_HEIGHT, text, COLOR_TEXT);
    if (state.status == WIFI_CONNECTED || state.status == WIFI_OWN_NETWORK) {
        snprintf(text, sizeof(text), "http://%s", state.ip);
        ESP_LOGI(TAG, "Web pad: %s, network \"%s\"", text, state.ssid);
        draw_code(text);
        draw_text(bottom, text, COLOR_ADDRESS);
    } else {
        language_text("menuConnecting", text, sizeof(text));
        draw_text((DISPLAY_HEIGHT - TEXT_HEIGHT) / 2, text, COLOR_TEXT);
    }
    // Strzalki jak na kartach z grami, czubkami przy krawedziach ekranu.
    for (int i = 0; i < 10; i++) {
        fill(6 + i, bottom + TEXT_HEIGHT / 2 - i * 3 / 4, 1, i * 3 / 4 * 2 + 1, COLOR_TEXT);
        fill(DISPLAY_WIDTH - 7 - i, bottom + TEXT_HEIGHT / 2 - i * 3 / 4, 1, i * 3 / 4 * 2 + 1, COLOR_TEXT);
    }
    lcd_show_screen(canvas);
}

void qrcard_hide(void)
{
#if LCD_SCALING
    // Obraz kart z grami moze byc mniejszy niz ekran, wiec wokol niego zostalby kawalek kodu.
    memset(canvas, 0, DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(*canvas));
    lcd_show_screen(canvas);
#endif
}
