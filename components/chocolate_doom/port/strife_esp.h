/**
 * @file
 * @brief Preparation of the Strife tables. \n
 *        Przygotowanie tabel Strife.
 */

#pragma once

/// @brief Copies the tables that Strife changes from flash to PSRAM and sets the default settings. Call
/// it before D_DoomMain(). \n
/// Kopiuje z flash do PSRAM tabele, które Strife zmienia, i ustawia domyślne ustawienia. Wołać przed
/// D_DoomMain().
void strife_init(void);
