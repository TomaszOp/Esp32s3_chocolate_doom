/**
 * @file
 * @brief Reading of the WAD directory and lumps. \n
 *        Odczyt katalogu i lumpów z pliku WAD.
 */

#include "wad.h"

#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "game_port.h"

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "wad";

esp_err_t wad_open(wad_t *wad, const char *path)
{
    struct {
        char id[4];
        int32_t num_lumps;
        int32_t directory;
    } header;
    esp_err_t ret = ESP_OK;

    wad->lumps = NULL;
    wad->fd = open(path, O_RDONLY);
    ESP_RETURN_ON_FALSE(wad->fd >= 0, ESP_ERR_NOT_FOUND, TAG, "cannot open %s", path);

    ESP_GOTO_ON_FALSE(game_file_read(wad->fd, 0, &header, sizeof(header)) == sizeof(header),
                      ESP_FAIL, fail, TAG, "header read error");
    ESP_GOTO_ON_FALSE(memcmp(header.id, "IWAD", 4) == 0 && header.num_lumps > 0
                      && header.num_lumps < 65536,
                      ESP_ERR_INVALID_RESPONSE, fail, TAG, "not a valid IWAD file");
    wad->num_lumps = header.num_lumps;

    size_t bytes = header.num_lumps * sizeof(wad_lump_t);
    wad->lumps = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    ESP_GOTO_ON_FALSE(wad->lumps, ESP_ERR_NO_MEM, fail, TAG, "out of memory for the directory");
    ESP_GOTO_ON_FALSE(game_file_read(wad->fd, header.directory, wad->lumps, bytes) == bytes,
                      ESP_FAIL, fail, TAG, "directory read error");
    return ESP_OK;

fail:
    wad_close(wad);
    return ret;
}

void wad_close(wad_t *wad)
{
    close(wad->fd);
    heap_caps_free(wad->lumps);
    wad->lumps = NULL;
}

const wad_lump_t *wad_find(const wad_t *wad, const char *name)
{
    for (int i = wad->num_lumps - 1; i >= 0; i--) {
        if (strncasecmp(wad->lumps[i].name, name, 8) == 0) {
            return &wad->lumps[i];
        }
    }
    return NULL;
}

esp_err_t wad_read(const wad_t *wad, const wad_lump_t *lump, void *dest)
{
    size_t got = game_file_read(wad->fd, lump->position, dest, lump->size);
    return got == (size_t)lump->size ? ESP_OK : ESP_FAIL;
}
