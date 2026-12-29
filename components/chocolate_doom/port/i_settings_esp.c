/**
 * @file
 * @brief Saves the settings by itself when they change in the menu. \n
 *        Samoczynny zapis ustawień po zmianie w menu.
 *
 * The engine saves settings only when quitting the game, and the board is usually just switched off
 * or reset.
 *
 * Silnik zapisuje ustawienia tylko przy wyjściu z gry, a płytkę zwykle po prostu się wyłącza albo
 * resetuje.
 */

#include <stdio.h>
#include <string.h>

#include "doomtype.h"
#if defined(GAME_HERETIC)
#include "doomdef.h"
#elif defined(GAME_DOOM)
#include "doomstat.h"
#include "m_menu.h"
#elif defined(GAME_STRIFE)
#include "doomstat.h"
#include "m_menu.h"
#include "p_dialog.h"
#else
#include "h2def.h"
#endif
#include "i_settings_esp.h"
#include "i_timer.h"
#include "m_config.h"
#include "p_local.h"
#include "s_sound.h"

#if defined(GAME_DOOM) || defined(GAME_STRIFE)
/// @brief Volume of sound effects under the name used by Hexen and Heretic. \n
/// Głośność efektów pod nazwą używaną w Hexenie i Hereticu.
#define snd_MaxVolume   sfxVolume
/// @brief Music volume under the name used by Hexen and Heretic. \n
/// Głośność muzyki pod nazwą używaną w Hexenie i Hereticu.
#define snd_MusicVolume musicVolume
#endif

#ifdef GAME_DOOM
/// @brief Messages on the screen under the name used by Hexen and Heretic. \n
/// Komunikaty na ekranie pod nazwą używaną w Hexenie i Hereticu.
#define messageson      showMessages
#else
#ifdef GAME_STRIFE
/// @brief Text of conversations on the screen. Strife has this setting instead of messages. \n
/// Tekst rozmów na ekranie. Strife ma to ustawienie zamiast komunikatów.
#define messageson      dialogshowtext
#endif
/// @brief Detail level of the picture. Only the menu of Doom can change it. \n
/// Szczegółowość obrazu. Zmienia ją tylko menu Dooma.
#define detailLevel     0
#endif

#ifndef GAME_STRIFE
/// @brief Volume of recorded voices. Only Strife has them. \n
/// Głośność nagranych głosów. Ma je tylko Strife.
#define voiceVolume     0
#endif

/// @brief Delay of the save in milliseconds. A slider moves one step at a time, so the save waits
/// until the player has finished. \n
/// Opóźnienie zapisu w milisekundach. Suwak przesuwa się po jednym kroku, więc zapis czeka, aż
/// gracz skończy.
#define SAVE_DELAY_MS   1500

/// @brief Settings that the player changes in the menu. \n
/// Ustawienia, które gracz zmienia w menu.
typedef struct
{
    /// @brief Volume of sound effects. \n
    /// Głośność efektów.
    int sfx_volume;
    /// @brief Music volume. \n
    /// Głośność muzyki.
    int music_volume;
    /// @brief Volume of voices, only in Strife. \n
    /// Głośność głosów, tylko w Strife.
    int voice_volume;
    /// @brief Size of the game view. \n
    /// Rozmiar widoku gry.
    int screen_size;
    /// @brief Mouse sensitivity. \n
    /// Czułość myszy.
    int mouse;
    /// @brief Messages on the screen, in Strife the text of conversations: on or off. \n
    /// Komunikaty na ekranie, w Strife tekst rozmów: włączone albo nie.
    int messages;
    /// @brief Detail level of the picture, only in Doom. \n
    /// Szczegółowość obrazu, tylko w Doomie.
    int detail;
} settings_t;

void I_SaveChangedSettings(void)
{
    static settings_t last, saved;
    static boolean ready;
    static int changed_at;
    settings_t now = { snd_MaxVolume, snd_MusicVolume, voiceVolume, screenblocks, mouseSensitivity, messageson,
                       detailLevel };
    int time = I_GetTimeMS();

    if (!ready)
    {
        // Pierwsze wywolanie jest juz po wczytaniu ustawien z karty.
        last = saved = now;
        ready = true;
    }
    if (memcmp(&now, &last, sizeof(now)) != 0)
    {
        last = now;
        changed_at = time;
    }
    if (memcmp(&now, &saved, sizeof(now)) != 0 && time - changed_at >= SAVE_DELAY_MS)
    {
        saved = now;
        M_SaveDefaults();
        printf("Game settings saved\n");
    }
}
