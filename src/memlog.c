/**
 * @file
 * @brief Free memory statistics of the three kinds of memory. \n
 *        Statystyki wolnej pamięci dla trzech jej rodzajów.
 */

#include "memlog.h"

#include <stdint.h>
#include <stdio.h>
#include "esp_heap_caps.h"

/// @brief Kinds of memory shown in the log. \n
/// Rodzaje pamięci pokazywane w logu.
static const struct {
    /// @brief Name in the log. \n
    /// Nazwa w logu.
    const char *name;
    /// @brief Memory type flags for the heap_caps functions. \n
    /// Flagi rodzaju pamięci dla funkcji heap_caps.
    uint32_t caps;
} heaps[] = {
    { "SRAM ", MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT },
    { "DMA  ", MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA },
    { "PSRAM", MALLOC_CAP_SPIRAM },
};

/// @brief Number of entries in heaps. \n
/// Liczba wpisów w heaps.
#define HEAPS   (sizeof(heaps) / sizeof(heaps[0]))

/**
 * @brief Lowest amount of free memory since memlog_start(), in bytes. \n
 *        Najniższy stan wolnej pamięci od memlog_start(), w bajtach.
 *
 * The value from heap_caps_get_minimum_free_size() counted from chip startup is 32 KB too low:
 * ESP-IDF sets this much SRAM aside as a separate DMA pool and records a minimum of 0 for it,
 * although nobody has used it.
 *
 * Wartość z heap_caps_get_minimum_free_size() liczona od startu układu jest za niska o 32 KB:
 * ESP-IDF odkłada tyle SRAM-u na osobną pulę DMA i wpisuje dla niej minimum 0, choć nikt jej nie
 * używał.
 */
static size_t lowest[HEAPS];

void memlog_start(void)
{
    for (int i = 0; i < HEAPS; i++) {
        lowest[i] = SIZE_MAX;
    }
    heap_caps_monitor_local_minimum_free_size_start();
}

void memlog_print(void)
{
    for (int i = 0; i < HEAPS; i++) {
        size_t recent = heap_caps_get_minimum_free_size(heaps[i].caps);

        if (recent < lowest[i]) {
            lowest[i] = recent;
        }
        printf("  %s: free %u KB, largest block %u KB, minimum: recent %u KB, since start %u KB\n",
               heaps[i].name,
               (unsigned)(heap_caps_get_free_size(heaps[i].caps) / 1024),
               (unsigned)(heap_caps_get_largest_free_block(heaps[i].caps) / 1024),
               (unsigned)(recent / 1024), (unsigned)(lowest[i] / 1024));
    }
    // Nastepny wpis pokaze dolki od tej chwili.
    heap_caps_monitor_local_minimum_free_size_stop();
    heap_caps_monitor_local_minimum_free_size_start();
}
