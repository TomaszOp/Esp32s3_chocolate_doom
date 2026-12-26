/**
 * @file
 * @brief Creating, checking and mapping the WAD copy in flash. \n
 *        Tworzenie, sprawdzanie i mapowanie kopii WAD-u we flash.
 */

#include "wadflash.h"

#include <string.h>
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_partition.h"
#include "esp_rom_crc.h"
#include "wadpack.h"

/// @brief Marker of a valid copy, the text "HXEN". \n
/// Znacznik poprawnej kopii, napis "HXEN".
#define HEADER_MAGIC    0x4E455848      // "HXEN"

/// @brief Start of the data in the partition. The header has its own sector. \n
/// Początek danych w partycji. Nagłówek ma własny sektor.
#define DATA_START      0x1000

/// @brief Number of bytes erased at a time. \n
/// Liczba bajtów kasowanych naraz.
#define ERASE_STEP      0x10000

/// @brief Number of bytes written at a time. \n
/// Liczba bajtów zapisywanych naraz.
#define COPY_CHUNK      (16 * 1024)

/// @brief Header of the copy. A different header means the copy must be made again. \n
/// Nagłówek kopii. Inny nagłówek oznacza, że kopię trzeba zrobić od nowa.
typedef struct {
    /// @brief HEADER_MAGIC. \n
    /// HEADER_MAGIC.
    uint32_t magic;
    /// @brief Checksum of the WAD directory. \n
    /// Suma kontrolna katalogu WAD-u.
    uint32_t directory_crc;
    /// @brief Checksum of the data layout in the partition. \n
    /// Suma kontrolna układu danych w partycji.
    uint32_t plan_crc;
    /// @brief Size of the data in bytes. \n
    /// Rozmiar danych w bajtach.
    uint32_t used;
} header_t;

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "wadflash";

/// @brief Position of each lump in flash or WADPACK_ON_CARD. \n
/// Położenie każdego lumpa we flash albo WADPACK_ON_CARD.
static uint32_t *offsets;

/// @brief Number of lumps in the WAD. \n
/// Liczba lumpów w WAD-zie.
static int num_lumps;

/// @brief Data mapped into memory. \n
/// Dane zmapowane do pamięci.
static const uint8_t *data;

/**
 * @brief Erases the partition and copies the selected lumps from the card. \n
 *        Kasuje partycję i kopiuje wybrane lumpy z karty.
 *
 * @param[in] part     Flash partition. \n
 *                     Partycja flash.
 * @param[in] wad      Open WAD file. \n
 *                     Otwarty plik WAD.
 * @param[in] header   Header, written at the end. \n
 *                     Nagłówek, zapisywany na końcu.
 * @param[in] progress Function that receives the progress in percent. \n
 *                     Funkcja, która dostaje postęp w procentach.
 * @return             ESP_OK or an error code. \n
 *                     ESP_OK albo kod błędu.
 */
static esp_err_t write_copy(const esp_partition_t *part, const wad_t *wad, const header_t *header,
                            void (*progress)(int percent))
{
    esp_err_t ret = ESP_OK;
    uint32_t total = DATA_START + header->used;
    uint32_t erase_size = (total + ERASE_STEP - 1) & ~(ERASE_STEP - 1);
    uint32_t written = 0;
    int last_percent = -1;
    uint8_t *lump = heap_caps_malloc(256 * 1024, MALLOC_CAP_SPIRAM);
    uint8_t *chunk = heap_caps_malloc(COPY_CHUNK, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    ESP_GOTO_ON_FALSE(lump && chunk, ESP_ERR_NO_MEM, done, TAG, "out of memory for copying");

    // Naglowek jest zapisywany na koncu, wiec przerwane kopiowanie zacznie sie od nowa.
    for (uint32_t pos = 0; pos < erase_size; pos += ERASE_STEP) {
        ESP_GOTO_ON_ERROR(esp_partition_erase_range(part, pos, ERASE_STEP), done, TAG, "flash erase");
        int percent = pos * 40ULL / erase_size;
        if (percent != last_percent) {
            progress(last_percent = percent);
        }
    }

    for (int i = 0; i < num_lumps; i++) {
        if (offsets[i] == WADPACK_ON_CARD) {
            continue;
        }
        uint32_t size = wad->lumps[i].size;
        ESP_GOTO_ON_ERROR(wad_read(wad, &wad->lumps[i], lump), done, TAG, "reading lump %d", i);
        // Podczas zapisu do flash PSRAM jest niedostepny, stad kopia w RAM-ie wewnetrznym.
        for (uint32_t pos = 0; pos < size; pos += COPY_CHUNK) {
            uint32_t n = size - pos < COPY_CHUNK ? size - pos : COPY_CHUNK;
            memcpy(chunk, lump + pos, n);
            ESP_GOTO_ON_ERROR(esp_partition_write(part, DATA_START + offsets[i] + pos, chunk, n),
                              done, TAG, "writing lump %d", i);
        }
        written += size;
        int percent = 40 + written * 60ULL / header->used;
        if (percent != last_percent) {
            progress(last_percent = percent);
        }
    }
    ESP_GOTO_ON_ERROR(esp_partition_write(part, 0, header, sizeof(*header)), done, TAG, "writing header");

done:
    heap_caps_free(lump);
    heap_caps_free(chunk);
    return ret;
}

esp_err_t wadflash_init(const wad_t *wad, void (*progress)(int percent))
{
    const esp_partition_t *part =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "wad");
    ESP_RETURN_ON_FALSE(part, ESP_ERR_NOT_FOUND, TAG, "no wad partition");

    num_lumps = wad->num_lumps;
    offsets = heap_caps_malloc(num_lumps * sizeof(*offsets), MALLOC_CAP_SPIRAM);
    ESP_RETURN_ON_FALSE(offsets, ESP_ERR_NO_MEM, TAG, "out of memory for the data layout");

    header_t header = {
        .magic = HEADER_MAGIC,
        .used = wadpack_plan(wad->lumps, num_lumps, part->size - DATA_START, offsets),
    };
    header.directory_crc = esp_rom_crc32_le(0, (const uint8_t *)wad->lumps, num_lumps * sizeof(wad_lump_t));
    header.plan_crc = esp_rom_crc32_le(0, (const uint8_t *)offsets, num_lumps * sizeof(*offsets));

    header_t found;
    ESP_RETURN_ON_ERROR(esp_partition_read(part, 0, &found, sizeof(found)), TAG, "reading header");
    if (memcmp(&found, &header, sizeof(header)) != 0) {
        ESP_LOGI(TAG, "Copying WAD data to flash: %u KB", (unsigned)(header.used / 1024));
        ESP_RETURN_ON_ERROR(write_copy(part, wad, &header, progress), TAG, "copying WAD");
    }

    esp_partition_mmap_handle_t handle;
    const void *mapped;
    ESP_RETURN_ON_ERROR(esp_partition_mmap(part, 0, DATA_START + header.used, ESP_PARTITION_MMAP_DATA, &mapped, &handle),
                        TAG, "flash mapping");
    data = (const uint8_t *)mapped + DATA_START;
    return ESP_OK;
}

const uint8_t *wadflash_lump(int lump)
{
    if (lump < 0 || lump >= num_lumps || offsets[lump] == WADPACK_ON_CARD) {
        return NULL;
    }
    return data + offsets[lump];
}
