/**
 * @file
 * @brief Parts needed only by Doom. Not compiled for the other games. \n
 *        Części potrzebne tylko Doomowi. Dla innych gier niekompilowane.
 */

#include <string.h>

#include "doomtype.h"
#include "doom_esp.h"
#include "g_game.h"
#include "i_endoom.h"
#include "i_system.h"
#include "info.h"
#include "net_dedicated.h"

/// @brief Original table of game states, kept in flash. In info.c it is called states, the name is
/// changed in CMakeLists.txt. \n
/// Oryginalna tabela stanów gry, trzymana we flash. W info.c nazywa się states, nazwę zmienia
/// CMakeLists.txt.
extern const state_t states_flash[NUMSTATES];

/// @brief Original table of object types, kept in flash. In info.c it is called mobjinfo. \n
/// Oryginalna tabela rodzajów obiektów, trzymana we flash. W info.c nazywa się mobjinfo.
extern const mobjinfo_t mobjinfo_flash[NUMMOBJTYPES];

/// @brief Table of game states used by the game, in PSRAM. Doom speeds up the demons in it on the
/// Nightmare level. \n
/// Tabela stanów używana przez grę, w PSRAM. Doom przyspiesza w niej demony na poziomie Nightmare.
state_t states[NUMSTATES];

/// @brief Table of object types used by the game, in PSRAM. Doom changes the speed of missiles in
/// it on the Nightmare level. \n
/// Tabela rodzajów obiektów używana przez grę, w PSRAM. Doom zmienia w niej szybkość pocisków na
/// poziomie Nightmare.
mobjinfo_t mobjinfo[NUMMOBJTYPES];

void doom_init(void)
{
    memcpy(states, states_flash, sizeof(states));
    memcpy(mobjinfo, mobjinfo_flash, sizeof(mobjinfo));
#if defined(GAME_FREEDOOM1) || defined(GAME_FREEDOOM2) || defined(GAME_HACX)
    // Zapisy duzych poziomow Freedoom i Hacx przekraczaja limit oryginalnego Dooma (176 KB).
    vanilla_savegame_limit = 0;
#endif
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
 * @brief Reads the memory at the address 0 of a DOS computer. \n
 *        Czyta pamięć pod adresem 0 komputera z systemem DOS.
 *
 * Doom reads that memory by mistake on some levels, and the recorded demos depend on it. The bytes
 * are the same as in Chocolate Doom (DOS 6.22). \n
 * Doom na niektórych poziomach czyta tę pamięć przez pomyłkę, a nagrane pokazy od tego zależą. Bajty
 * są takie same jak w Chocolate Doom (DOS 6.22).
 *
 * @param[in] offset Address, 0-9. \n
 *                   Adres, 0-9.
 * @param[out] value Place for the value. \n
 *                   Miejsce na wartość.
 * @param[in] size   Size of the value in bytes. \n
 *                   Rozmiar wartości w bajtach.
 * @return           true when the memory has been read. \n
 *                   true, gdy pamięć została odczytana.
 */
boolean I_GetMemoryValue(unsigned int offset, void *value, int size)
{
    static const byte dos_memory[10] = { 0x57, 0x92, 0x19, 0x00, 0xF4, 0x06, 0x70, 0x00, 0x16, 0x00 };

    if (size < 0 || offset + size > sizeof(dos_memory))
    {
        return false;
    }
    memcpy(value, dos_memory + offset, size);
    return true;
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
