/**
 * @file
 * @brief Copying the program of a game from the card to flash and running it. \n
 *        Kopiowanie programu gry z karty do flash i jego uruchamianie.
 *
 * The bootloader makes sure that the menu comes back after every restart. It runs a program selected
 * with esp_ota_set_boot_partition() once and then waits for the program to confirm that it works
 * (CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE). The games never do that, so the next time the bootloader
 * returns to the menu. This also works when a game hangs.
 *
 * O powrót do menu po każdym restarcie dba program startowy (bootloader). Program wybrany funkcją
 * esp_ota_set_boot_partition() uruchamia raz i czeka, aż ten potwierdzi, że działa
 * (CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE). Gry nigdy tego nie robią, więc następnym razem wraca menu.
 * Działa to także wtedy, gdy gra się zawiesi.
 */

#include "slot.h"

#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "esp_app_format.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "game_port.h"

/// @brief Number of bytes erased at a time. \n
/// Liczba bajtów kasowanych naraz.
#define ERASE_STEP      0x10000

/// @brief Number of bytes copied at a time. \n
/// Liczba bajtów kopiowanych naraz.
#define COPY_CHUNK      (16 * 1024)

/// @brief Length of the checksum at the end of a program file. \n
/// Długość sumy kontrolnej na końcu pliku programu.
#define HASH_SIZE       32

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "slot";

/**
 * @brief Finds the flash partition for the program of a game. \n
 *        Znajduje partycję flash na program gry.
 *
 * @return Partition or NULL. \n
 *         Partycja albo NULL.
 */
static const esp_partition_t *find_slot(void)
{
    return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL);
}

/**
 * @brief Checks whether the slot holds a correct program with this checksum. \n
 *        Sprawdza, czy we flash jest poprawny program o tej sumie kontrolnej.
 *
 * @param[in] slot Partition of the program. \n
 *                 Partycja programu.
 * @param[in] hash Checksum from the end of the file (HASH_SIZE bytes). \n
 *                 Suma kontrolna z końca pliku (HASH_SIZE bajtów).
 * @return         true when nothing has to be copied. \n
 *                 true, gdy nic nie trzeba kopiować.
 */
static bool holds(const esp_partition_t *slot, const uint8_t *hash)
{
    uint8_t found[HASH_SIZE];

    return esp_partition_get_sha256(slot, found) == ESP_OK && memcmp(found, hash, HASH_SIZE) == 0;
}

/**
 * @brief Erases the slot and copies the file to it. \n
 *        Kasuje miejsce na program i kopiuje do niego plik.
 *
 * @param[in] slot     Partition of the program. \n
 *                     Partycja programu.
 * @param[in] fd       Open program file. \n
 *                     Otwarty plik programu.
 * @param[in] size     File size in bytes. \n
 *                     Rozmiar pliku w bajtach.
 * @param[in] progress Function that receives the progress in percent. \n
 *                     Funkcja, która dostaje postęp w procentach.
 * @return             ESP_OK or an error code. \n
 *                     ESP_OK albo kod błędu.
 */
static esp_err_t copy(const esp_partition_t *slot, int fd, uint32_t size, void (*progress)(int percent))
{
    esp_err_t ret = ESP_OK;
    // Podczas zapisu do flash PSRAM jest niedostepny, stad bufor w RAM-ie wewnetrznym.
    uint8_t *chunk = heap_caps_malloc(COPY_CHUNK, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    ESP_RETURN_ON_FALSE(chunk, ESP_ERR_NO_MEM, TAG, "out of memory for copying");
    for (uint32_t pos = 0; pos < size; pos += ERASE_STEP) {
        progress(pos * 40ULL / size);
        ESP_GOTO_ON_ERROR(esp_partition_erase_range(slot, pos, ERASE_STEP), done, TAG, "flash erase");
    }
    for (uint32_t pos = 0; pos < size; pos += COPY_CHUNK) {
        uint32_t n = size - pos < COPY_CHUNK ? size - pos : COPY_CHUNK;
        progress(40 + pos * 60ULL / size);
        ESP_GOTO_ON_FALSE(game_file_read(fd, pos, chunk, n) == n, ESP_FAIL, done, TAG, "file read error");
        ESP_GOTO_ON_ERROR(esp_partition_write(slot, pos, chunk, n), done, TAG, "flash write");
    }
    progress(100);

done:
    heap_caps_free(chunk);
    return ret;
}

esp_err_t slot_load(const char *path, void (*progress)(int percent))
{
    const esp_partition_t *slot = find_slot();
    esp_image_header_t header;
    uint8_t hash[HASH_SIZE];
    struct stat st;
    esp_err_t ret = ESP_OK;

    ESP_RETURN_ON_FALSE(slot, ESP_ERR_NOT_FOUND, TAG, "no program partition");
    int fd = open(path, O_RDONLY);
    ESP_RETURN_ON_FALSE(fd >= 0, ESP_ERR_NOT_FOUND, TAG, "cannot open %s", path);

    ESP_GOTO_ON_FALSE(fstat(fd, &st) == 0 && st.st_size > sizeof(header) + HASH_SIZE && st.st_size <= slot->size,
                      ESP_ERR_INVALID_RESPONSE, done, TAG, "%s: wrong size", path);
    ESP_GOTO_ON_FALSE(game_file_read(fd, 0, &header, sizeof(header)) == sizeof(header)
                      && game_file_read(fd, st.st_size - HASH_SIZE, hash, HASH_SIZE) == HASH_SIZE,
                      ESP_FAIL, done, TAG, "%s: read error", path);
    ESP_GOTO_ON_FALSE(header.magic == ESP_IMAGE_HEADER_MAGIC && header.chip_id == ESP_CHIP_ID_ESP32S3
                      && header.hash_appended == 1,
                      ESP_ERR_INVALID_RESPONSE, done, TAG, "%s is not an ESP32-S3 program", path);

    if (holds(slot, hash)) {
        ESP_LOGI(TAG, "%s is already in flash", path);
        goto done;
    }
    ESP_LOGI(TAG, "Copying %s to flash: %u KB", path, (unsigned)(st.st_size / 1024));
    ESP_GOTO_ON_ERROR(copy(slot, fd, st.st_size, progress), done, TAG, "copying the program");
    ESP_GOTO_ON_FALSE(holds(slot, hash), ESP_ERR_INVALID_RESPONSE, done, TAG, "%s is damaged", path);

done:
    close(fd);
    return ret;
}

esp_err_t slot_start(void)
{
    const esp_partition_t *slot = find_slot();

    ESP_RETURN_ON_FALSE(slot, ESP_ERR_NOT_FOUND, TAG, "no program partition");
    ESP_RETURN_ON_ERROR(esp_ota_set_boot_partition(slot), TAG, "selecting the program");
    esp_restart();
}
