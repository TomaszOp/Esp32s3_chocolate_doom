/**
 * @file
 * @brief Parts needed only by Heretic. Not compiled for Hexen. \n
 *        Części potrzebne tylko Hereticowi. Dla Hexena niekompilowane.
 */

#include <string.h>

#include "doomdef.h"
#include "heretic_esp.h"
#include "i_endoom.h"

/// @brief Original table of object types, kept in flash. In info.c it is called mobjinfo, the name
/// is changed in CMakeLists.txt. \n
/// Oryginalna tabela rodzajów obiektów, trzymana we flash. W info.c nazywa się mobjinfo, nazwę
/// zmienia CMakeLists.txt.
extern const mobjinfo_t mobjinfo_flash[NUMMOBJTYPES];

/// @brief Table of object types used by the game, in PSRAM. Heretic changes the speed of missiles in
/// it when a new game starts. \n
/// Tabela rodzajów obiektów używana przez grę, w PSRAM. Heretic zmienia w niej szybkość pocisków
/// na początku nowej gry.
mobjinfo_t mobjinfo[NUMMOBJTYPES];

void heretic_init(void)
{
    memcpy(mobjinfo, mobjinfo_flash, sizeof(mobjinfo));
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
