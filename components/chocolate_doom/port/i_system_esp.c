/**
 * @file
 * @brief Startup, memory and ending of the game. Replaces i_system.c and i_main.c of the engine. \n
 *        Start, pamięć i koniec gry. Zamiennik i_system.c i i_main.c silnika.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "SDL_filesystem.h"
#include "config.h"
#include "doomtype.h"
#include "game_port.h"
#if defined(GAME_HERETIC)
#include "heretic_esp.h"
#elif defined(GAME_DOOM)
#include "doom_esp.h"
#elif defined(GAME_STRIFE)
#include "strife_esp.h"
#endif
#include "i_system.h"
#include "m_argv.h"
#include "m_misc.h"

/// @brief Function called at the end of the game. \n
/// Funkcja wołana na końcu gry.
typedef struct atexit_entry_s
{
    /// @brief Function to call. \n
    /// Funkcja do wywołania.
    atexit_func_t func;
    /// @brief true = call it also after an error. \n
    /// true = wołaj także po błędzie.
    boolean run_on_error;
    /// @brief Next entry in the list. \n
    /// Następny wpis na liście.
    struct atexit_entry_s *next;
} atexit_entry_t;

/// @brief List of functions, the last added one is first. \n
/// Lista funkcji, ostatnio dodana jest pierwsza.
static atexit_entry_t *exit_funcs;

/// @brief Directory for the configuration and saved games. \n
/// Katalog na konfigurację i zapisy gry.
static const char *pref_path;

/**
 * @brief Main function of the engine (h2_main.c or d_main.c). Does not return. \n
 *        Główna funkcja silnika (h2_main.c albo d_main.c). Nie wraca.
 */
void D_DoomMain(void);

void game_run(const char *wad_path, const char *data_dir)
{
    static char *args[6];

    pref_path = data_dir;
    args[0] = GAME_NAME;
    args[1] = "-iwad";
    args[2] = M_StringDuplicate(wad_path);
    args[3] = "-savedir";
    args[4] = M_StringDuplicate(data_dir);
    args[5] = "-noautoload";
    myargv = args;
    myargc = arrlen(args);
    M_SetExeDir();

#if defined(GAME_HERETIC)
    heretic_init();
#elif defined(GAME_DOOM)
    doom_init();
#elif defined(GAME_STRIFE)
    strife_init();
#endif
    D_DoomMain();
}

char *SDL_GetPrefPath(const char *org, const char *app)
{
    return M_StringJoin(pref_path, "/", NULL);
}

/**
 * @brief Allocates the game memory. \n
 *        Przydziela pamięć gry.
 *
 * @param[out] size Size in bytes. \n
 *                  Rozmiar w bajtach.
 * @return          Address of the memory. \n
 *                  Adres pamięci.
 */
byte *I_ZoneBase(int *size)
{
    byte *base = port_alloc_zone(size);

    if (base == NULL)
    {
        I_Error("Not enough memory for game data");
    }
    printf("Game memory: %i KB\n", *size / 1024);

    return base;
}

/**
 * @brief Adds a function to be called at the end of the game. \n
 *        Dodaje funkcję wołaną na końcu gry.
 *
 * @param[in] func         Function. \n
 *                         Funkcja.
 * @param[in] run_if_error true = call it also after an error. \n
 *                         true = wołaj także po błędzie.
 */
void I_AtExit(atexit_func_t func, boolean run_if_error)
{
    atexit_entry_t *entry = malloc(sizeof(*entry));

    if (entry == NULL)
    {
        I_Error("I_AtExit: out of memory");
    }
    entry->func = func;
    entry->run_on_error = run_if_error;
    entry->next = exit_funcs;
    exit_funcs = entry;
}

/**
 * @brief Ends the game normally. Does not return. \n
 *        Kończy grę normalnie. Nie wraca.
 */
void I_Quit(void)
{
    for (atexit_entry_t *e = exit_funcs; e != NULL; e = e->next)
    {
        e->func();
    }
    port_quit();
}

/**
 * @brief Stops the game after an error. Does not return. \n
 *        Zatrzymuje grę po błędzie. Nie wraca.
 *
 * @param[in] error Message in the printf() format, followed by its values. \n
 *                  Komunikat w formacie printf(), a po nim jego wartości.
 */
void I_Error(const char *error, ...)
{
    static boolean already_quitting;
    static char message[256];
    va_list args;

    if (!already_quitting)
    {
        already_quitting = true;
        va_start(args, error);
        M_vsnprintf(message, sizeof(message), error, args);
        va_end(args);

        for (atexit_entry_t *e = exit_funcs; e != NULL; e = e->next)
        {
            if (e->run_on_error)
            {
                e->func();
            }
        }
    }
    port_fatal_error(message);
}

/**
 * @brief Changes the size of a block. Stops the game when there is not enough memory. \n
 *        Zmienia rozmiar bloku. Zatrzymuje grę, gdy brakuje pamięci.
 *
 * @param[in] ptr  Current block or NULL. \n
 *                 Dotychczasowy blok albo NULL.
 * @param[in] size New size in bytes. \n
 *                 Nowy rozmiar w bajtach.
 * @return         New block. \n
 *                 Nowy blok.
 */
void *I_Realloc(void *ptr, size_t size)
{
    void *new_ptr = realloc(ptr, size);

    if (size != 0 && new_ptr == NULL)
    {
        I_Error("I_Realloc: failed to allocate %u bytes", (unsigned int) size);
    }
    return new_ptr;
}

/**
 * @brief Prints a startup message. \n
 *        Wypisuje komunikat startowy.
 *
 * @param[in] text Message. \n
 *                 Komunikat.
 */
void I_PrintBanner(const char *text)
{
    puts(text);
}

/// @brief Prints a dividing line. Does nothing on the ESP32. \n
/// Wypisuje linię oddzielającą. Na ESP32 nic nie robi.
void I_PrintDivider(void)
{
}

/**
 * @brief Prints the name of the game. \n
 *        Wypisuje nazwę gry.
 *
 * @param[in] gamedescription Name of the game. \n
 *                            Nazwa gry.
 */
void I_PrintStartupBanner(const char *gamedescription)
{
    puts(gamedescription);
}
