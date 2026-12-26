/**
 * @file
 * @brief WAD file on the SD card and lumps in flash. Replaces w_file_stdc.c. \n
 *        Plik WAD na karcie SD i lumpy w pamięci flash. Zamiennik w_file_stdc.c.
 */

#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "doomtype.h"
#include "game_port.h"
#include "i_system.h"
#include "m_misc.h"
#include "w_file.h"
#include "w_wad.h"
#include "z_zone.h"

/// @brief File on the SD card. \n
/// Plik na karcie SD.
typedef struct
{
    /// @brief Part known to the engine, must be first. \n
    /// Część znana silnikowi, musi być pierwsza.
    wad_file_t wad;
    /// @brief File descriptor. \n
    /// Deskryptor pliku.
    int fd;
} sd_wad_file_t;

/**
 * @brief Opens a WAD file on the card. \n
 *        Otwiera plik WAD na karcie.
 *
 * @param[in] path File path. \n
 *                 Ścieżka do pliku.
 * @return         Open file or NULL. \n
 *                 Otwarty plik albo NULL.
 */
static wad_file_t *SD_OpenFile(const char *path)
{
    sd_wad_file_t *result;
    struct stat st;
    int fd = open(path, O_RDONLY);

    if (fd < 0)
    {
        return NULL;
    }
    if (fstat(fd, &st) != 0)
    {
        close(fd);
        return NULL;
    }
    result = Z_Malloc(sizeof(*result), PU_STATIC, 0);
    result->wad.file_class = &stdc_wad_file;
    result->wad.mapped = NULL;
    result->wad.length = st.st_size;
    result->wad.path = M_StringDuplicate(path);
    result->fd = fd;

    return &result->wad;
}

/**
 * @brief Closes a file. \n
 *        Zamyka plik.
 *
 * @param[in] wad WAD file. \n
 *                Plik WAD.
 */
static void SD_CloseFile(wad_file_t *wad)
{
    close(((sd_wad_file_t *) wad)->fd);
    Z_Free(wad);
}

/**
 * @brief Reads from the card. \n
 *        Czyta z karty.
 *
 * @param[in] wad     WAD file. \n
 *                    Plik WAD.
 * @param[in] offset  Position in the file. \n
 *                    Położenie w pliku.
 * @param[out] buffer Place for the data. \n
 *                    Miejsce na dane.
 * @param[in] len     Number of bytes. \n
 *                    Liczba bajtów.
 * @return            Number of bytes read. \n
 *                    Liczba przeczytanych bajtów.
 */
static size_t SD_Read(wad_file_t *wad, unsigned int offset, void *buffer, size_t len)
{
    return game_file_read(((sd_wad_file_t *) wad)->fd, offset, buffer, len);
}

/// @brief File functions for the SD card, under the name that the engine expects. \n
/// Funkcje plikowe dla karty SD, pod nazwą, której oczekuje silnik.
wad_file_class_t stdc_wad_file =
{
    SD_OpenFile,
    SD_CloseFile,
    SD_Read,
};

/**
 * @brief Copies lump data from flash. \n
 *        Kopiuje dane lumpa z flash.
 *
 * @param[in] wad     WAD file. \n
 *                    Plik WAD.
 * @param[in] offset  Position relative to the mapped address. \n
 *                    Położenie względem zmapowanego adresu.
 * @param[out] buffer Place for the data. \n
 *                    Miejsce na dane.
 * @param[in] len     Number of bytes. \n
 *                    Liczba bajtów.
 * @return            Always len. \n
 *                    Zawsze len.
 */
static size_t Flash_Read(wad_file_t *wad, unsigned int offset, void *buffer, size_t len)
{
    memcpy(buffer, wad->mapped + offset, len);
    return len;
}

/// @brief File functions for lumps in flash. \n
/// Funkcje plikowe dla lumpów we flash.
static wad_file_class_t flash_class = { NULL, NULL, Flash_Read };

/**
 * @brief The original W_AddFile() of the engine. \n
 *        Oryginalna funkcja W_AddFile() silnika.
 *
 * @param[in] filename File path. \n
 *                     Ścieżka do pliku.
 * @return             Open file or NULL. \n
 *                     Otwarty plik albo NULL.
 */
wad_file_t *__real_W_AddFile(const char *filename);

/**
 * @brief Adds a WAD file and points the engine to the lumps copied to flash. \n
 *        Dodaje plik WAD i wskazuje silnikowi lumpy skopiowane do flash.
 *
 * The linker redirects W_AddFile() calls here (the wrap option). Lumps copied to flash get a
 * "mapped" file, so the engine reads them directly, without copying them to RAM.
 *
 * Linker kieruje tu wywołania W_AddFile() (opcja wrap). Lumpy skopiowane do flash dostają
 * "zmapowany" plik, więc silnik czyta je wprost, bez kopiowania do RAM-u.
 *
 * @param[in] filename File path. \n
 *                     Ścieżka do pliku.
 * @return             Open file or NULL. \n
 *                     Otwarty plik albo NULL.
 */
wad_file_t *__wrap_W_AddFile(const char *filename)
{
    static wad_file_t flash_wad;
    unsigned int first = numlumps;
    wad_file_t *result = __real_W_AddFile(filename);

    // Tylko glowny WAD jest kopiowany do flash.
    if (result == NULL || first != 0)
    {
        return result;
    }

    flash_wad = *result;
    flash_wad.file_class = &flash_class;
    for (unsigned int i = 0; i < numlumps; i++)
    {
        const byte *data = port_flash_lump(i);

        if (data == NULL)
        {
            continue;
        }
        if (flash_wad.mapped == NULL)
        {
            flash_wad.mapped = (byte *) data;
        }
        lumpinfo[i]->wad_file = &flash_wad;
        lumpinfo[i]->position = data - flash_wad.mapped;
    }
    return result;
}
