/**
 * @file
 * @brief Fast reading from the SD card into any memory. Used by the games and by the multiloader. \n
 *        Szybki odczyt z karty SD do dowolnej pamięci. Używają go gry i program multiloader.
 */

#include <string.h>
#include <unistd.h>

#include "game_port.h"

/// @brief Card sector size in bytes. \n
/// Rozmiar sektora karty w bajtach.
#define SECTOR_SIZE     512

/// @brief Size of the bounce buffer in bytes. \n
/// Rozmiar bufora pośredniego w bajtach.
#define BOUNCE_SIZE     (8 * 1024)

/**
 * @brief Bounce buffer in internal RAM. \n
 *        Bufor pośredni w wewnętrznym RAM-ie.
 *
 * The SD driver reads many sectors at a time only into internal memory, so the data goes through
 * this buffer.
 *
 * Sterownik SD czyta wiele sektorów naraz tylko do pamięci wewnętrznej, dlatego dane idą przez ten
 * bufor.
 */
static uint8_t bounce[BOUNCE_SIZE] __attribute__((aligned(64)));

size_t game_file_read(int fd, uint32_t offset, void *buffer, size_t len)
{
    size_t done = 0;

    while (done < len)
    {
        // Odczyt od poczatku sektora, zeby karta dostawala duze, rowne zadania.
        unsigned int skip = (offset + done) % SECTOR_SIZE;
        size_t want = len - done;
        ssize_t got;

        if (want > BOUNCE_SIZE - skip)
        {
            want = BOUNCE_SIZE - skip;
        }
        if (lseek(fd, offset + done - skip, SEEK_SET) < 0)
        {
            break;
        }
        got = read(fd, bounce, skip + want);
        if (got <= (ssize_t) skip)
        {
            break;
        }
        got -= skip;
        memcpy((uint8_t *) buffer + done, bounce + skip, got);
        done += got;
        if ((size_t) got < want)
        {
            break;
        }
    }
    return done;
}
