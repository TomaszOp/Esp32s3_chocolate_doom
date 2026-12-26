/**
 * @file
 * @brief Music: the OPL player of the engine (i_oplmusic.c) connected to the game. \n
 *        Muzyka: odtwarzacz OPL z silnika (i_oplmusic.c) podłączony do gry.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doomtype.h"
#include "game_port.h"
#include "i_sound.h"
#include "i_system.h"
#include "m_misc.h"

/// @brief true when the player has started. \n
/// true, gdy odtwarzacz się uruchomił.
static boolean enabled;

// ---------- Temporary file in memory / Plik tymczasowy w pamięci ----------
// The player saves every song to a file and reads it right back. The SD card is not needed
// for this, so CMakeLists.txt replaces its file functions with the ones below.
//
// Odtwarzacz zapisuje każdy utwór do pliku i zaraz go wczytuje. Karta SD nie jest
// do tego potrzebna, więc CMakeLists.txt podmienia mu funkcje plikowe na te poniżej.

/// @brief Contents of the temporary file, NULL when there is none. \n
/// Zawartość pliku tymczasowego, NULL, gdy go nie ma.
static void *song_file;

/// @brief Size of the file in bytes. \n
/// Rozmiar pliku w bajtach.
static int song_length;

/**
 * @brief Replaces M_TempFile(). The name does not matter, because the file is in memory. \n
 *        Zastępuje M_TempFile(). Nazwa nie ma znaczenia, bo plik jest w pamięci.
 *
 * @param[in] name File name. \n
 *                 Nazwa pliku.
 * @return         Copy of the name, to be freed by the caller. \n
 *                 Kopia nazwy, zwalnia ją wołający.
 */
char *Music_TempFile(const char *name)
{
    return M_StringDuplicate(name);
}

/**
 * @brief Replaces M_WriteFile(). Keeps the song in memory. \n
 *        Zastępuje M_WriteFile(). Zachowuje utwór w pamięci.
 *
 * @param[in] name   Not used, there is only one file. \n
 *                   Nieużywane, plik jest tylko jeden.
 * @param[in] source Data. \n
 *                   Dane.
 * @param[in] length Size in bytes. \n
 *                   Rozmiar w bajtach.
 * @return           false when there is not enough memory. \n
 *                   false, gdy brakuje pamięci.
 */
boolean Music_WriteFile(const char *name, const void *source, int length)
{
    free(song_file);
    song_file = malloc(length);
    song_length = length;
    if (song_file == NULL)
    {
        return false;
    }
    memcpy(song_file, source, length);
    return true;
}

/**
 * @brief Replaces fopen(). Opens the song kept in memory. \n
 *        Zastępuje fopen(). Otwiera utwór zachowany w pamięci.
 *
 * @param[in] name Not used, there is only one file. \n
 *                 Nieużywane, plik jest tylko jeden.
 * @param[in] mode Mode as in fopen(). \n
 *                 Tryb jak w fopen().
 * @return         Open file or NULL. \n
 *                 Otwarty plik albo NULL.
 */
FILE *Music_fopen(const char *name, const char *mode)
{
    return song_file != NULL ? fmemopen(song_file, song_length, mode) : NULL;
}

/**
 * @brief Replaces remove(). Frees the song. \n
 *        Zastępuje remove(). Zwalnia utwór.
 *
 * @param[in] name Not used, there is only one file. \n
 *                 Nieużywane, plik jest tylko jeden.
 * @return         Always 0. \n
 *                 Zawsze 0.
 */
int Music_remove(const char *name)
{
    free(song_file);
    song_file = NULL;
    return 0;
}

/**
 * @brief Replaces I_Realloc() in the player. \n
 *        Zastępuje I_Realloc() w odtwarzaczu.
 *
 * The list of song events grows one by one. Rounding the size up saves copying.
 *
 * Lista zdarzeń utworu rośnie po jednym. Zaokrąglenie rozmiaru w górę oszczędza kopiowania.
 *
 * @param[in] ptr  Current block or NULL. \n
 *                 Dotychczasowy blok albo NULL.
 * @param[in] size Required size in bytes. \n
 *                 Potrzebny rozmiar w bajtach.
 * @return         New block. \n
 *                 Nowy blok.
 */
void *Music_Realloc(void *ptr, size_t size)
{
    return I_Realloc(ptr, (size + 4095) & ~4095);
}

// ---------- Functions for the game / Funkcje dla gry ----------

/**
 * @brief Starts the player and the music task. \n
 *        Uruchamia odtwarzacz i zadanie muzyki.
 */
void I_InitMusic(void)
{
    if (!port_music_enabled())
    {
        printf("Music disabled\n");
        return;
    }
    enabled = music_opl_module.Init();
    if (enabled)
    {
        port_music_start();
    }
}

/**
 * @brief Stops the player. \n
 *        Zamyka odtwarzacz.
 */
void I_ShutdownMusic(void)
{
    if (enabled)
    {
        enabled = false;
        music_opl_module.Shutdown();
    }
}

/**
 * @brief Sets the music volume. \n
 *        Ustawia głośność muzyki.
 *
 * @param[in] volume Volume, 0-127. \n
 *                   Głośność, 0-127.
 */
void I_SetMusicVolume(int volume)
{
    if (enabled)
    {
        music_opl_module.SetMusicVolume(volume);
    }
}

/**
 * @brief Pauses the music. \n
 *        Wstrzymuje muzykę.
 */
void I_PauseSong(void)
{
    if (enabled)
    {
        music_opl_module.PauseMusic();
    }
}

/**
 * @brief Resumes paused music. \n
 *        Wznawia wstrzymaną muzykę.
 */
void I_ResumeSong(void)
{
    if (enabled)
    {
        music_opl_module.ResumeMusic();
    }
}

/**
 * @brief Prepares a song for playing. \n
 *        Przygotowuje utwór do grania.
 *
 * @param[in] data Song data from the WAD. \n
 *                 Dane utworu z WAD-u.
 * @param[in] len  Size in bytes. \n
 *                 Rozmiar w bajtach.
 * @return         Song handle or NULL. \n
 *                 Uchwyt utworu albo NULL.
 */
void *I_RegisterSong(void *data, int len)
{
    return enabled ? music_opl_module.RegisterSong(data, len) : NULL;
}

/**
 * @brief Frees a song. \n
 *        Zwalnia utwór.
 *
 * @param[in] handle Song from I_RegisterSong(). \n
 *                   Utwór z I_RegisterSong().
 */
void I_UnRegisterSong(void *handle)
{
    if (enabled && handle != NULL)
    {
        music_opl_module.UnRegisterSong(handle);
    }
}

/**
 * @brief Starts playing a song. \n
 *        Zaczyna grać utwór.
 *
 * @param[in] handle  Song from I_RegisterSong(). \n
 *                    Utwór z I_RegisterSong().
 * @param[in] looping true = repeat the song. \n
 *                    true = powtarzaj utwór.
 */
void I_PlaySong(void *handle, boolean looping)
{
    if (enabled && handle != NULL)
    {
        music_opl_module.PlaySong(handle, looping);
    }
}

/**
 * @brief Stops the music. \n
 *        Zatrzymuje muzykę.
 */
void I_StopSong(void)
{
    if (enabled)
    {
        music_opl_module.StopSong();
    }
}

/**
 * @brief Checks whether music is playing. \n
 *        Sprawdza, czy gra muzyka.
 *
 * @return true when a song is playing. \n
 *         true, gdy gra utwór.
 */
boolean I_MusicIsPlaying(void)
{
    return enabled && music_opl_module.MusicIsPlaying();
}
