/**
 * @file
 * @brief Reading of the title picture from a WAD. \n
 *        Odczyt obrazu tytułowego z pliku WAD.
 */

#include "title.h"

#include <stdbool.h>
#include "esp_heap_caps.h"
#include "lcd.h"

/**
 * @brief Draws a full screen picture in the column format used by Doom. \n
 *        Rysuje obraz na cały ekran zapisany kolumnami, w formacie Dooma.
 *
 * The picture starts with its width and height (16 bits each), two 16-bit offsets and a table of
 * 32-bit column positions. A column is a list of posts: first row, length, one unused byte, pixels,
 * one unused byte. The row 255 ends the column.
 *
 * Obraz zaczyna się od szerokości i wysokości (po 16 bitów), dwóch przesunięć po 16 bitów i tabeli
 * 32-bitowych położeń kolumn. Kolumna to lista odcinków: pierwszy wiersz, długość, nieużywany bajt,
 * piksele, nieużywany bajt. Wiersz 255 kończy kolumnę.
 *
 * @param[in] patch Picture data. \n
 *                  Dane obrazu.
 * @param[in] size  Data size in bytes. \n
 *                  Rozmiar danych w bajtach.
 * @param[out] dest Frame of GAME_WIDTH x GAME_HEIGHT pixels. \n
 *                  Klatka GAME_WIDTH x GAME_HEIGHT pikseli.
 */
static void draw_patch(const uint8_t *patch, uint32_t size, uint8_t *dest)
{
    if (size < 8) {
        return;
    }
    int width = patch[0] | patch[1] << 8;

    for (int x = 0; x < width && x < GAME_WIDTH && 8 + 4 * (x + 1) <= size; x++) {
        const uint8_t *entry = patch + 8 + 4 * x;
        uint32_t pos = entry[0] | entry[1] << 8 | entry[2] << 16 | (uint32_t)entry[3] << 24;
        while (pos < size - 3 && patch[pos] != 0xFF && patch[pos + 1] <= size - 3 - pos) {
            for (int i = 0; i < patch[pos + 1]; i++) {
                int y = patch[pos] + i;
                if (y < GAME_HEIGHT) {
                    dest[y * GAME_WIDTH + x] = patch[pos + 3 + i];
                }
            }
            pos += patch[pos + 1] + 4;
        }
    }
}

esp_err_t title_load(const wad_t *wad, uint8_t *pixels, uint8_t *palette)
{
    const wad_lump_t *playpal = wad_find(wad, "PLAYPAL");
    const wad_lump_t *image = wad_find(wad, "TITLEPIC");

    if (!image) {
        image = wad_find(wad, "TITLE");
    }
    if (!playpal || playpal->size < TITLE_PALETTE_SIZE || !image || image->size <= 0) {
        return ESP_ERR_NOT_FOUND;
    }

    // Lump PLAYPAL ma wiele palet, a obraz tytulowy uzywa pierwszej.
    wad_lump_t first = *playpal;
    first.size = TITLE_PALETTE_SIZE;
    esp_err_t err = wad_read(wad, &first, palette);
    if (err != ESP_OK) {
        return err;
    }
    if (image->size == GAME_WIDTH * GAME_HEIGHT) {
        return wad_read(wad, image, pixels);
    }
    uint8_t *patch = heap_caps_malloc(image->size, MALLOC_CAP_SPIRAM);
    if (!patch) {
        return ESP_ERR_NO_MEM;
    }
    err = wad_read(wad, image, patch);
    if (err == ESP_OK) {
        draw_patch(patch, image->size, pixels);
    }
    heap_caps_free(patch);
    return err;
}
