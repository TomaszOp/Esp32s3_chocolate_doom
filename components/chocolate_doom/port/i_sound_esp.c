/**
 * @file
 * @brief Sound effects. Replaces i_sound.c of the engine. Music is in i_music_esp.c. \n
 *        Efekty dźwiękowe. Zamiennik i_sound.c silnika. Muzyka jest w i_music_esp.c.
 */

#include <string.h>

#include "doomtype.h"
#include "game_port.h"
#include "i_sound.h"
#include "m_config.h"
#include "m_misc.h"
#include "w_wad.h"
#include "z_zone.h"

/// @brief Number of sounds that can play at the same time. \n
/// Liczba dźwięków, które mogą grać jednocześnie.
#define NUM_CHANNELS    16

/// @brief Value that means unchanged pitch. \n
/// Wartość oznaczająca niezmienioną wysokość dźwięku.
#define NORM_PITCH      127

/// @brief Mixer channel. \n
/// Kanał miksera.
typedef struct
{
    /// @brief 8-bit samples, NULL when the channel is free. \n
    /// Próbki 8-bitowe, NULL, gdy kanał jest wolny.
    const byte *samples;
    /// @brief Number of samples. \n
    /// Liczba próbek.
    uint32_t length;
    /// @brief Current position, 48.16 fixed point. Recorded voices in Strife are longer than 65535
    /// samples. \n
    /// Bieżące położenie, liczba stałoprzecinkowa 48.16. Nagrane głosy w Strife są dłuższe niż 65535
    /// próbek.
    uint64_t position;
    /// @brief Position change per output sample, 16.16 fixed point. \n
    /// Zmiana położenia na jedną próbkę wyjściową, liczba stałoprzecinkowa 16.16.
    uint32_t step;
    /// @brief Volume, 0-127. \n
    /// Głośność, 0-127.
    int volume;
    /// @brief Lump to release, or -1. \n
    /// Lump do zwolnienia albo -1.
    int lump;
} channel_t;

/// @brief Sampling rate in Hz. \n
/// Częstotliwość próbkowania w Hz.
int snd_samplerate = GAME_SOUND_RATE;

/// @brief Sound cache size, required by the engine, not used. \n
/// Rozmiar bufora dźwięków, wymagany przez silnik, nieużywany.
int snd_cachesize = 0;

/// @brief Length of a sound buffer in milliseconds, required by the engine, not used. \n
/// Długość bufora dźwięku w milisekundach, wymagana przez silnik, nieużywana.
int snd_maxslicetime_ms = 28;

/// @brief External music player command, required by the engine, not used. \n
/// Polecenie zewnętrznego odtwarzacza muzyki, wymagane przez silnik, nieużywane.
char *snd_musiccmd = "";

/// @brief Changing the pitch of sounds: greater than 0 = on, 0 = off, -1 = game default. \n
/// Zmiana wysokości dźwięków: powyżej 0 = włączona, 0 = wyłączona, -1 = domyślnie dla gry.
int snd_pitchshift = -1;

/// @brief Music device checked by the engine. This port always plays through the emulated OPL2. \n
/// Urządzenie muzyczne sprawdzane przez silnik. Ten port zawsze gra przez emulowany OPL2.
int snd_musicdevice = SNDDEVICE_NONE;

/// @brief Sound effects device, required by the engine, not used. \n
/// Urządzenie dla efektów, wymagane przez silnik, nieużywane.
int snd_sfxdevice = SNDDEVICE_SB;

/// @brief Mixer channels, protected by port_sound_lock(). \n
/// Kanały miksera, chronione przez port_sound_lock().
static channel_t channels[NUM_CHANNELS];

void game_sound_mix(int16_t *out, int samples)
{
    port_sound_lock();
    for (int i = 0; i < samples; i++)
    {
        int sum = 0;

        for (int c = 0; c < NUM_CHANNELS; c++)
        {
            channel_t *ch = &channels[c];

            if (ch->samples == NULL)
            {
                continue;
            }
            sum += (ch->samples[ch->position >> 16] - 128) * ch->volume;
            ch->position += ch->step;
            if ((ch->position >> 16) >= ch->length)
            {
                ch->samples = NULL;
            }
        }
        out[i] = sum > INT16_MAX ? INT16_MAX : sum < INT16_MIN ? INT16_MIN : sum;
    }
    port_sound_unlock();
}

/**
 * @brief Stops a channel and releases its data. \n
 *        Zatrzymuje kanał i zwalnia jego dane.
 *
 * @param[in] channel Channel number. \n
 *                    Numer kanału.
 */
void I_StopSound(int channel)
{
    channel_t *ch;

    if (channel < 0 || channel >= NUM_CHANNELS)
    {
        return;
    }
    ch = &channels[channel];
    port_sound_lock();
    ch->samples = NULL;
    port_sound_unlock();

    if (ch->lump >= 0)
    {
        int lump = ch->lump;

        ch->lump = -1;
        // Ten sam dzwiek moze grac jeszcze na innym kanale.
        for (int c = 0; c < NUM_CHANNELS; c++)
        {
            if (channels[c].lump == lump)
            {
                return;
            }
        }
        W_ReleaseLumpNum(lump);
    }
}

/**
 * @brief Starts a sound effect. \n
 *        Zaczyna grać efekt dźwiękowy.
 *
 * @param[in] sfxinfo Sound description. \n
 *                    Opis dźwięku.
 * @param[in] channel Channel number. \n
 *                    Numer kanału.
 * @param[in] vol     Volume, 0-127. \n
 *                    Głośność, 0-127.
 * @param[in] sep     Position between the speakers, not used: sound is mono. \n
 *                    Położenie między głośnikami, nieużywane: dźwięk jest mono.
 * @param[in] pitch   Pitch, NORM_PITCH = unchanged. \n
 *                    Wysokość, NORM_PITCH = bez zmian.
 * @return            Channel number or -1 when the sound cannot be played. \n
 *                    Numer kanału albo -1, gdy dźwięku nie da się zagrać.
 */
int I_StartSound(sfxinfo_t *sfxinfo, int channel, int vol, int sep, int pitch)
{
    const byte *data;
    uint32_t length;
    uint32_t rate;
    int lump = sfxinfo->lumpnum;
    int size;
    channel_t *ch;

    if (channel < 0 || channel >= NUM_CHANNELS)
    {
        return -1;
    }
    I_StopSound(channel);

    size = W_LumpLength(lump);
    if (size < 8)
    {
        return -1;
    }
    data = W_CacheLumpNum(lump, PU_STATIC);
    rate = data[2] | data[3] << 8;
    length = data[4] | data[5] << 8 | data[6] << 16 | (uint32_t) data[7] << 24;

    // Te same warunki co w i_sdlsound.c.
    if (data[0] != 3 || data[1] != 0 || length > size - 8 || length <= 48)
    {
        W_ReleaseLumpNum(lump);
        return -1;
    }

    ch = &channels[channel];
    port_sound_lock();
    ch->length = length - 32;
    ch->position = 0;
    ch->step = (rate << 16) / GAME_SOUND_RATE;
    if (snd_pitchshift > 0 && pitch > 0)
    {
        ch->step = (uint64_t) ch->step * pitch / NORM_PITCH;
    }
    ch->volume = vol < 0 ? 0 : vol > 127 ? 127 : vol;
    ch->lump = lump;
    ch->samples = data + 8 + 16;
    port_sound_unlock();

    return channel;
}

/**
 * @brief Checks whether a channel is playing. \n
 *        Sprawdza, czy kanał gra.
 *
 * @param[in] channel Channel number. \n
 *                    Numer kanału.
 * @return            true when it is playing. \n
 *                    true, gdy gra.
 */
boolean I_SoundIsPlaying(int channel)
{
    return channel >= 0 && channel < NUM_CHANNELS && channels[channel].samples != NULL;
}

/**
 * @brief Changes the volume of a playing sound. \n
 *        Zmienia głośność grającego dźwięku.
 *
 * @param[in] channel Channel number. \n
 *                    Numer kanału.
 * @param[in] vol     Volume, 0-127. \n
 *                    Głośność, 0-127.
 * @param[in] sep     Position between the speakers, not used: sound is mono. \n
 *                    Położenie między głośnikami, nieużywane: dźwięk jest mono.
 */
void I_UpdateSoundParams(int channel, int vol, int sep)
{
    if (channel >= 0 && channel < NUM_CHANNELS)
    {
        channels[channel].volume = vol < 0 ? 0 : vol > 127 ? 127 : vol;
    }
}

/**
 * @brief Releases the memory of sounds that have ended. \n
 *        Zwalnia pamięć dźwięków, które się skończyły.
 */
void I_UpdateSound(void)
{
    // Zwalnia pamiec dzwiekow, ktore juz sie skonczyly.
    for (int c = 0; c < NUM_CHANNELS; c++)
    {
        if (channels[c].samples == NULL && channels[c].lump >= 0)
        {
            I_StopSound(c);
        }
    }
}

/**
 * @brief Finds the lump with the data of a sound. \n
 *        Znajduje lump z danymi dźwięku.
 *
 * @param[in] sfxinfo Sound description. \n
 *                    Opis dźwięku.
 * @return            Lump number. \n
 *                    Numer lumpa.
 */
int I_GetSfxLumpNum(sfxinfo_t *sfxinfo)
{
    if (sfxinfo->link != NULL)
    {
        sfxinfo = sfxinfo->link;
    }
#if defined(GAME_DOOM) || defined(GAME_STRIFE)
    // W Doomie i Strife nazwy lumpow z dzwiekami zaczynaja sie od "ds".
    char name[9];

    M_snprintf(name, sizeof(name), "ds%s", sfxinfo->name);
    return W_GetNumForName(name);
#else
    return W_GetNumForName(sfxinfo->name);
#endif
}

/**
 * @brief Prepares the mixer channels. \n
 *        Przygotowuje kanały miksera.
 *
 * @param[in] mission Game version, not used. \n
 *                    Wersja gry, nieużywana.
 */
void I_InitSound(GameMission_t mission)
{
    for (int c = 0; c < NUM_CHANNELS; c++)
    {
        channels[c].lump = -1;
    }
}

/**
 * @brief Silences all channels. \n
 *        Wycisza wszystkie kanały.
 */
void I_ShutdownSound(void)
{
    port_sound_lock();
    for (int c = 0; c < NUM_CHANNELS; c++)
    {
        channels[c].samples = NULL;
    }
    port_sound_unlock();
}

/**
 * @brief Registers sound settings in the configuration file. \n
 *        Rejestruje ustawienia dźwięku w pliku konfiguracji.
 */
void I_BindSoundVariables(void)
{
    M_BindIntVariable("snd_pitchshift", &snd_pitchshift);
}

/// @brief Loads sounds in advance. Does nothing on the ESP32. \n
/// Wczytuje dźwięki na zapas. Na ESP32 nic nie robi.
void I_PrecacheSounds(sfxinfo_t *sounds, int num_sounds) {}
