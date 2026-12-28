/**
 * @file
 * @brief Drawing of text with the font from font.h. \n
 *        Rysowanie napisów czcionką z font.h.
 */

#include "text.h"

#include <stddef.h>
#include "font.h"
#include "lcd.h"

/**
 * @brief Reads the next character of a UTF-8 text. \n
 *        Odczytuje następny znak napisu w UTF-8.
 *
 * @param[in,out] text Current position, moved to the next character. \n
 *                     Bieżące miejsce, przesuwane do następnego znaku.
 * @return             Character code, 0 at the end. \n
 *                     Kod znaku, 0 na końcu.
 */
static uint32_t next_char(const char **text)
{
    const uint8_t *p = (const uint8_t *)*text;
    uint32_t code = *p;

    if (code == 0) {
        return 0;
    }
    p++;
    if (code >= 0xC0) {
        code &= code < 0xE0 ? 0x1F : code < 0xF0 ? 0x0F : 0x07;
        while ((*p & 0xC0) == 0x80) {
            code = code << 6 | (*p++ & 0x3F);
        }
    }
    *text = (const char *)p;
    return code;
}

/**
 * @brief Finds the shape of a character. \n
 *        Znajduje kształt znaku.
 *
 * @param[in] code Character code. \n
 *                 Kod znaku.
 * @return         Shape, '?' for characters that are not in the font. \n
 *                 Kształt, '?' dla znaków, których nie ma w czcionce.
 */
static const glyph_t *find_glyph(uint32_t code)
{
    const glyph_t *unknown = NULL;

    for (size_t i = 0; i < sizeof(glyphs) / sizeof(glyphs[0]); i++) {
        if (glyphs[i].code == code) {
            return &glyphs[i];
        }
        if (glyphs[i].code == '?') {
            unknown = &glyphs[i];
        }
    }
    return unknown;
}

void text_draw(uint16_t *canvas, int width, int height, int center_x, int y, const char *text, uint32_t rgb)
{
    uint16_t shades[16];
    int text_width = 0;
    uint32_t code;

    for (int i = 0; i < 16; i++) {
        shades[i] = lcd_color((rgb >> 16 & 0xFF) * i / 15, (rgb >> 8 & 0xFF) * i / 15, (rgb & 0xFF) * i / 15);
    }
    for (const char *p = text; (code = next_char(&p)) != 0;) {
        text_width += find_glyph(code)->width;
    }

    int x = center_x - text_width / 2;
    for (const char *p = text; (code = next_char(&p)) != 0;) {
        const glyph_t *glyph = find_glyph(code);
        for (int i = 0; i < glyph->width * TEXT_HEIGHT; i++) {
            int px = x + i % glyph->width;
            int py = y + i / glyph->width;
            uint8_t pair = font_pixels[glyph->offset + i / 2];
            uint8_t shade = i & 1 ? pair & 15 : pair >> 4;
            if (shade && px >= 0 && px < width && py >= 0 && py < height) {
                canvas[py * width + px] = shades[shade];
            }
        }
        x += glyph->width;
    }
}
