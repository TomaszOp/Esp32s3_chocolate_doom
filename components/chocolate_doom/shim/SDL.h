/**
 * @file
 * @brief Minimal replacement of the main SDL2 header. \n
 *        Minimalny zamiennik głównego nagłówka SDL2.
 */

#pragma once

#include "SDL_stdinc.h"
#include "SDL_endian.h"
#include "game_port.h"

/// @brief SDL event, required only as a type name. \n
/// Zdarzenie SDL, potrzebne tylko jako nazwa typu.
typedef union {
    /// @brief Not used, a union cannot be empty. \n
    /// Nieużywane, unia nie może być pusta.
    int unused;
} SDL_Event;

/// @brief Flag for SDL_Init(), not used. \n
/// Flaga dla SDL_Init(), nieużywana.
#define SDL_INIT_TIMER                          0

/// @brief Name of an SDL option, not used. \n
/// Nazwa opcji SDL, nieużywana.
#define SDL_HINT_WINDOWS_DISABLE_THREAD_NAMING  ""

/// @brief Sets an SDL option. Does nothing. \n
/// Ustawia opcję SDL. Nic nie robi.
#define SDL_SetHint(name, value)    ((void)0)

/// @brief Starts SDL. Does nothing. \n
/// Uruchamia SDL. Nic nie robi.
#define SDL_Init(flags)             ((void)0)

/// @brief Returns the time since startup in milliseconds. \n
/// Zwraca czas od startu w milisekundach.
#define SDL_GetTicks()              port_time_ms()

/// @brief Pauses the current task for the given number of milliseconds. \n
/// Wstrzymuje bieżące zadanie na podaną liczbę milisekund.
#define SDL_Delay(ms)               port_sleep_ms(ms)
