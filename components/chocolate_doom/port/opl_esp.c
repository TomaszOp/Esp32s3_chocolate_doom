/**
 * @file
 * @brief OPL2 chip emulated by DBOPL. Replaces opl/opl.c and opl/opl_sdl.c. \n
 *        Układ OPL2 emulowany przez DBOPL. Zamiennik opl/opl.c i opl/opl_sdl.c.
 *
 * The OPL3 emulator from chocolate-doom 3.1.1 is more accurate, but it always computes all 36
 * operators at 49.7 kHz, which would take a whole ESP32-S3 core.
 *
 * Emulator OPL3 z chocolate-doom 3.1.1 jest dokładniejszy, ale liczy zawsze wszystkie 36 operatorów
 * przy 49,7 kHz, a to zajęłoby cały rdzeń ESP32-S3.
 */

#include <stdint.h>

#include "dbopl.h"
#include "game_port.h"
#include "opl.h"
#include "opl_queue.h"

/// @brief Maximum number of samples computed at a time. \n
/// Największa liczba próbek liczonych naraz.
#define MAX_CHUNK   256

/// @brief State of the emulated chip. \n
/// Stan emulowanego układu.
static Chip chip;

/// @brief Queue of player events, NULL when the chip is off. \n
/// Kolejka zdarzeń odtwarzacza, NULL, gdy układ jest wyłączony.
static opl_callback_queue_t *queue;

/// @brief Time computed from the samples produced, in microseconds. \n
/// Czas liczony z wytworzonych próbek, w mikrosekundach.
static uint64_t now_us;

/// @brief Total time of pauses, shifts the events in the queue. \n
/// Łączny czas pauz, przesuwa zdarzenia w kolejce.
static uint64_t pause_us;

/// @brief Not zero = music is paused. \n
/// Różne od zera = muzyka jest wstrzymana.
static int paused;

/**
 * @brief Starts the emulated chip. \n
 *        Uruchamia emulowany układ.
 *
 * @param[in] port_base Port of a real card, not used. \n
 *                      Port prawdziwej karty, nieużywany.
 * @return              Always OPL_INIT_OPL2. \n
 *                      Zawsze OPL_INIT_OPL2.
 */
opl_init_result_t OPL_Init(unsigned int port_base)
{
    DBOPL_InitTables();
    Chip__Chip(&chip);
    Chip__Setup(&chip, GAME_SOUND_RATE);
    now_us = pause_us = 0;
    paused = 0;
    queue = OPL_Queue_Create();

    return OPL_INIT_OPL2;
}

/**
 * @brief Turns the chip off and frees the queue. \n
 *        Wyłącza układ i zwalnia kolejkę.
 */
void OPL_Shutdown(void)
{
    OPL_Lock();
    if (queue != NULL)
    {
        OPL_Queue_Destroy(queue);
        queue = NULL;
    }
    OPL_Unlock();
}

/// @brief Sets the sampling rate. Does nothing, the rate is always GAME_SOUND_RATE. \n
/// Ustawia częstotliwość próbkowania. Nic nie robi, bo zawsze jest nią GAME_SOUND_RATE.
void OPL_SetSampleRate(unsigned int rate)
{
}

/**
 * @brief Writes a register of the chip. \n
 *        Zapisuje rejestr układu.
 *
 * @param[in] reg   Register number. \n
 *                  Numer rejestru.
 * @param[in] value Value. \n
 *                  Wartość.
 */
void OPL_WriteRegister(int reg, int value)
{
    OPL_Lock();
    Chip__WriteReg(&chip, reg, value);
    OPL_Unlock();
}

/**
 * @brief Sets the initial register values. \n
 *        Ustawia początkowe wartości rejestrów.
 *
 * The values are the same as in opl.c, without writes to the OPL3 registers that do not exist here.
 *
 * Wartości są takie same jak w opl.c, bez zapisów do rejestrów OPL3, których tu nie ma.
 *
 * @param[in] opl3 Not used. \n
 *                 Nieużywane.
 */
void OPL_InitRegisters(int opl3)
{
    int r;

    for (r = OPL_REGS_LEVEL; r <= OPL_REGS_LEVEL + OPL_NUM_OPERATORS; r++)
    {
        OPL_WriteRegister(r, 0x3f);
    }
    for (r = OPL_REGS_ATTACK; r <= OPL_REGS_WAVEFORM + OPL_NUM_OPERATORS; r++)
    {
        OPL_WriteRegister(r, 0x00);
    }
    for (r = 1; r < OPL_REGS_LEVEL; r++)
    {
        OPL_WriteRegister(r, 0x00);
    }
    OPL_WriteRegister(OPL_REG_WAVEFORM_ENABLE, 0x20);
    OPL_WriteRegister(OPL_REG_FM_MODE, 0x40);
}

/**
 * @brief Schedules a player function call. \n
 *        Planuje wywołanie funkcji odtwarzacza.
 *
 * @param[in] us       Delay in microseconds. \n
 *                     Opóźnienie w mikrosekundach.
 * @param[in] callback Function. \n
 *                     Funkcja.
 * @param[in] data     Its argument. \n
 *                     Jej argument.
 */
void OPL_SetCallback(uint64_t us, opl_callback_t callback, void *data)
{
    OPL_Lock();
    if (queue != NULL)
    {
        OPL_Queue_Push(queue, callback, data, now_us - pause_us + us);
    }
    OPL_Unlock();
}

/**
 * @brief Changes the times of scheduled calls when the tempo changes. \n
 *        Zmienia czasy zaplanowanych wywołań przy zmianie tempa.
 *
 * @param[in] factor Multiplier of the remaining time. \n
 *                   Mnożnik pozostałego czasu.
 */
void OPL_AdjustCallbacks(float factor)
{
    OPL_Lock();
    if (queue != NULL)
    {
        OPL_Queue_AdjustCallbacks(queue, now_us, factor);
    }
    OPL_Unlock();
}

/**
 * @brief Removes all scheduled calls. \n
 *        Usuwa wszystkie zaplanowane wywołania.
 */
void OPL_ClearCallbacks(void)
{
    OPL_Lock();
    if (queue != NULL)
    {
        OPL_Queue_Clear(queue);
    }
    OPL_Unlock();
}

/**
 * @brief Pauses or resumes the player events. \n
 *        Wstrzymuje albo wznawia zdarzenia odtwarzacza.
 *
 * @param[in] value Not zero = pause. \n
 *                  Różne od zera = pauza.
 */
void OPL_SetPaused(int value)
{
    paused = value;
}

/**
 * @brief Takes the music lock. \n
 *        Zajmuje blokadę muzyki.
 */
void OPL_Lock(void)
{
    port_music_lock();
}

/**
 * @brief Releases the music lock. \n
 *        Zwalnia blokadę muzyki.
 */
void OPL_Unlock(void)
{
    port_music_unlock();
}

/**
 * @brief Returns how many samples can be computed before the player must change registers again. \n
 *        Zwraca, ile próbek można policzyć, zanim odtwarzacz znów musi zmienić rejestry.
 *
 * @param[in] limit Upper limit of the result. \n
 *                  Górna granica wyniku.
 * @return          Number of samples. \n
 *                  Liczba próbek.
 */
static int SamplesToNextEvent(int limit)
{
    uint64_t next;
    uint64_t samples;

    if (paused || OPL_Queue_IsEmpty(queue))
    {
        return limit;
    }
    next = OPL_Queue_Peek(queue) + pause_us;
    if (next <= now_us)
    {
        return 0;
    }
    samples = ((next - now_us) * GAME_SOUND_RATE + OPL_SECOND - 1) / OPL_SECOND;
    return samples < limit ? samples : limit;
}

/**
 * @brief Moves the time forward and calls the events that are due. \n
 *        Przesuwa czas i woła zdarzenia, na które przyszła pora.
 *
 * @param[in] samples Number of samples computed. \n
 *                    Liczba policzonych próbek.
 */
static void AdvanceTime(int samples)
{
    // Reszta z dzielenia, zeby tempo nie zalezalo od wielkosci kawalkow.
    static uint32_t remainder;
    uint64_t us;
    opl_callback_t callback;
    void *data;

    us = (uint64_t) samples * OPL_SECOND + remainder;
    remainder = us % GAME_SOUND_RATE;
    us /= GAME_SOUND_RATE;
    now_us += us;
    if (paused)
    {
        pause_us += us;
    }
    while (!paused && !OPL_Queue_IsEmpty(queue)
        && now_us >= OPL_Queue_Peek(queue) + pause_us
        && OPL_Queue_Pop(queue, &callback, &data))
    {
        callback(data);
    }
}

void game_music_render(int16_t *out, int samples)
{
    static int32_t buffer[MAX_CHUNK];

    while (samples > 0)
    {
        int count = samples < MAX_CHUNK ? samples : MAX_CHUNK;

        OPL_Lock();
        if (queue != NULL)
        {
            count = SamplesToNextEvent(count);
            Chip__GenerateBlock2(&chip, count, buffer);
            for (int i = 0; i < count; i++)
            {
                int32_t s = buffer[i];

                out[i] = s > INT16_MAX ? INT16_MAX : s < INT16_MIN ? INT16_MIN : s;
            }
            AdvanceTime(count);
        }
        else
        {
            for (int i = 0; i < count; i++)
            {
                out[i] = 0;
            }
        }
        OPL_Unlock();
        out += count;
        samples -= count;
    }
}
