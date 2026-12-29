/**
 * @file
 * @brief Parts needed only by Strife. Not compiled for the other games. \n
 *        Części potrzebne tylko grze Strife. Dla innych gier niekompilowane.
 */

#include <string.h>

#include "doomstat.h"
#include "doomtype.h"
#include "i_endoom.h"
#include "i_system.h"
#include "info.h"
#include "net_dedicated.h"
#include "p_dialog.h"
#include "strife_esp.h"
#include "w_wad.h"
#include "z_zone.h"

/// @brief Original table of game states, kept in flash. In info.c it is called states, the name is
/// changed in CMakeLists.txt. \n
/// Oryginalna tabela stanów gry, trzymana we flash. W info.c nazywa się states, nazwę zmienia
/// CMakeLists.txt.
extern const state_t states_flash[NUMSTATES];

/// @brief Original table of object types, kept in flash. In info.c it is called mobjinfo. \n
/// Oryginalna tabela rodzajów obiektów, trzymana we flash. W info.c nazywa się mobjinfo.
extern const mobjinfo_t mobjinfo_flash[NUMMOBJTYPES];

/// @brief Table of game states used by the game, in PSRAM. Strife changes the speed of enemies in it
/// on the easiest and the hardest level. \n
/// Tabela stanów używana przez grę, w PSRAM. Strife zmienia w niej szybkość przeciwników na
/// najłatwiejszym i najtrudniejszym poziomie.
state_t states[NUMSTATES];

/// @brief Table of object types used by the game, in PSRAM. Strife changes the speed of missiles in
/// it. \n
/// Tabela rodzajów obiektów używana przez grę, w PSRAM. Strife zmienia w niej szybkość pocisków.
mobjinfo_t mobjinfo[NUMMOBJTYPES];

void strife_init(void)
{
    memcpy(states, states_flash, sizeof(states));
    memcpy(mobjinfo, mobjinfo_flash, sizeof(mobjinfo));
    // Oryginal domyslnie ukrywa tekst rozmow, ktore maja nagrany glos, a wlacza go klawisz F8, ktorego tu
    // nie ma. Wartosc show_talk z pliku ustawien na karcie jest wazniejsza.
    dialogshowtext = true;
}

/**
 * @brief Frees a lump with a conversation script, unless it is in flash. \n
 *        Zwalnia lump ze skryptem rozmów, chyba że leży we flash.
 *
 * p_dialog.c calls it instead of Z_Free(), see CMakeLists.txt. A lump in flash was never allocated and
 * Z_Free() would stop the game.
 *
 * p_dialog.c woła ją zamiast Z_Free(), patrz CMakeLists.txt. Lump we flash nigdy nie był przydzielony i
 * Z_Free() zatrzymałaby grę.
 *
 * @param[in] ptr Data returned by W_CacheLumpNum(). \n
 *                Dane zwrócone przez W_CacheLumpNum().
 */
void Strife_FreeLump(void *ptr)
{
    for (unsigned int i = 0; i < numlumps; i++)
    {
        if (lumpinfo[i]->cache == ptr)
        {
            Z_Free(ptr);
            return;
        }
    }
}

/**
 * @brief Allocates a picture for the transition between screens and frees the one from the previous
 *        transition. \n
 *        Przydziela obraz do przejścia między ekranami i zwalnia ten z poprzedniego przejścia.
 *
 * f_wipe.c calls it instead of Z_Malloc(), see CMakeLists.txt. Each transition allocates three pictures
 * in the same order and never frees them.
 *
 * f_wipe.c woła ją zamiast Z_Malloc(), patrz CMakeLists.txt. Każde przejście przydziela trzy obrazy w tej
 * samej kolejności i nigdy ich nie zwalnia.
 *
 * @param[in] size Size in bytes. \n
 *                 Rozmiar w bajtach.
 * @param[in] tag  Kind of the memory block. \n
 *                 Rodzaj bloku pamięci.
 * @param[in] user Not used, always NULL here. \n
 *                 Nieużywany, tutaj zawsze NULL.
 * @return         Allocated memory. \n
 *                 Przydzielona pamięć.
 */
void *Strife_WipeMalloc(int size, int tag, void *user)
{
    static void *pictures[3];
    static int next;
    void **picture = &pictures[next];

    next = (next + 1) % 3;
    if (*picture != NULL)
    {
        Z_Free(*picture);
    }
    *picture = Z_Malloc(size, tag, NULL);
    return *picture;
}

/**
 * @brief Shows the PC text screen when quitting. Does nothing on the ESP32, which restarts. \n
 *        Pokazuje ekran tekstowy PC przy wyjściu. Na ESP32 nic nie robi, bo płytka się restartuje.
 *
 * @param[in] endoom_data Screen contents. \n
 *                        Zawartość ekranu.
 */
void I_Endoom(byte *endoom_data)
{
}

/**
 * @brief Runs a network game server. Stops the game, because the network game is not supported. \n
 *        Uruchamia serwer gry sieciowej. Zatrzymuje grę, bo gra sieciowa nie jest obsługiwana.
 */
void NET_DedicatedServer(void)
{
    I_Error("Network game is not supported");
}

/**
 * @brief Tells whether the console can draw a progress bar with backspaces. \n
 *        Mówi, czy konsola umie rysować pasek postępu znakami cofania.
 *
 * @return Always false, so that the log stays readable. \n
 *         Zawsze false, żeby log był czytelny.
 */
boolean I_ConsoleStdout(void)
{
    return false;
}
