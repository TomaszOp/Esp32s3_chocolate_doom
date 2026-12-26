/**
 * @file
 * @brief Data layout of the WAD copy in flash. \n
 *        Układ danych kopii WAD-u we flash.
 */

#include "wadpack.h"

#include <stdbool.h>
#include <string.h>

/**
 * @brief Returns the lump size rounded up to WADPACK_ALIGN. \n
 *        Zwraca rozmiar lumpa zaokrąglony w górę do WADPACK_ALIGN.
 *
 * @param[in] lump Directory entry. \n
 *                 Wpis katalogu.
 * @return         Size in bytes. \n
 *                 Rozmiar w bajtach.
 */
static uint32_t aligned_size(const wad_lump_t *lump)
{
    return ((uint32_t)lump->size + WADPACK_ALIGN - 1) & ~(uint32_t)(WADPACK_ALIGN - 1);
}

/**
 * @brief Checks the lump name. \n
 *        Sprawdza nazwę lumpa.
 *
 * @param[in] lump Directory entry. \n
 *                 Wpis katalogu.
 * @param[in] name Expected name, in capital letters. \n
 *                 Oczekiwana nazwa, wielkimi literami.
 * @return         true when the names are the same. \n
 *                 true, gdy nazwy są takie same.
 */
static bool name_is(const wad_lump_t *lump, const char *name)
{
    return strncmp(lump->name, name, sizeof(lump->name)) == 0;
}

/**
 * @brief Checks whether the lump is part of a level. \n
 *        Sprawdza, czy lump jest częścią poziomu.
 *
 * Level data directly follows the MAPxx marker. It is read once, when a level is entered.
 *
 * Dane poziomu idą zaraz po znaczniku MAPxx. Są czytane raz, przy wejściu na poziom.
 *
 * @param[in] lump Directory entry. \n
 *                 Wpis katalogu.
 * @return         true for level data. \n
 *                 true dla danych poziomu.
 */
static bool is_map_data(const wad_lump_t *lump)
{
    static const char *const names[] = {
        "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS",
        "NODES", "SECTORS", "REJECT", "BLOCKMAP", "BEHAVIOR",
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (name_is(lump, names[i])) {
            return true;
        }
    }
    return false;
}

uint32_t wadpack_plan(const wad_lump_t *lumps, int count, uint32_t capacity, uint32_t *offsets)
{
    uint32_t used = 0;
    bool in_graphics = false;

    // Najpierw duszki, tekstury i podlogi: sa potrzebne w kazdej klatce.
    for (int i = 0; i < count; i++) {
        offsets[i] = WADPACK_ON_CARD;
        if (name_is(&lumps[i], "S_START") || name_is(&lumps[i], "P_START") || name_is(&lumps[i], "F_START")) {
            in_graphics = true;
        } else if (name_is(&lumps[i], "S_END") || name_is(&lumps[i], "P_END") || name_is(&lumps[i], "F_END")) {
            in_graphics = false;
        }
        if (in_graphics && lumps[i].size > 0 && aligned_size(&lumps[i]) <= capacity - used) {
            offsets[i] = used;
            used += aligned_size(&lumps[i]);
        }
    }

    // Potem reszta (dzwieki, menu, czcionki) od najmniejszych, dopoki jest miejsce.
    // Duze lumpy, ktore zostana na karcie, czyta sie rzadko.
    for (int32_t limit = 1024; limit <= 256 * 1024; limit *= 2) {
        for (int i = 0; i < count; i++) {
            if (offsets[i] == WADPACK_ON_CARD && lumps[i].size > 0 && lumps[i].size <= limit
                && !is_map_data(&lumps[i]) && aligned_size(&lumps[i]) <= capacity - used) {
                offsets[i] = used;
                used += aligned_size(&lumps[i]);
            }
        }
    }
    return used;
}
