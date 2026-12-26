/**
 * @file
 * @brief Picture. Replaces i_video.c and i_videohr.c of the engine. \n
 *        Obraz. Zamiennik i_video.c i i_videohr.c silnika.
 */

#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "doomtype.h"
#include "game_port.h"
#include "i_input_esp.h"
#include "i_timer.h"
#include "i_video.h"
#include "i_videohr.h"
#include "m_config.h"
#include "tables.h"
#include "v_video.h"
#include "w_wad.h"
#include "z_zone.h"

/// @brief Picture into which the game draws. \n
/// Obraz, w którym rysuje gra.
pixel_t *I_VideoBuffer = NULL;

/// @brief Brightness correction level, 0-4, changed in the game with F11. \n
/// Poziom korekcji jasności, 0-4, w grze zmieniany klawiszem F11.
int usegamma = 0;

/// @brief true = the program works as a screensaver, always false here. \n
/// true = program działa jako wygaszacz ekranu, tu zawsze false.
boolean screensaver_mode = false;

/// @brief true = the game window is visible, always true here. \n
/// true = okno gry jest widoczne, tu zawsze true.
boolean screenvisible = true;

/// @brief 1 = screenshots in PNG format, always 0 here. \n
/// 1 = zrzuty ekranu w formacie PNG, tu zawsze 0.
int png_screenshots = 0;

/// @brief Joystick events are held back until this game time. Set by the menu. \n
/// Do tego czasu gry zdarzenia joysticka są wstrzymane. Ustawia to menu.
unsigned int joywait = 0;

/// @brief 0 = no mouse. \n
/// 0 = bez myszy.
int usemouse = 0;

/// @brief Picture buffer. It must be in fast internal memory, the default place for variables. \n
/// Bufor obrazu. Musi być w szybkiej pamięci wewnętrznej, domyślnym miejscu zmiennych.
static pixel_t framebuffer[SCREENWIDTH * SCREENHEIGHT];

/// @brief Current palette after brightness correction, 3 bytes for each color. \n
/// Bieżąca paleta po korekcji jasności, po 3 bajty na kolor.
static byte palette[256 * 3];

/**
 * @brief Prepares the picture buffer and the initial palette. \n
 *        Przygotowuje bufor obrazu i początkową paletę.
 */
void I_InitGraphics(void)
{
    I_VideoBuffer = framebuffer;
    V_RestoreBuffer();
    I_SetPalette(W_CacheLumpName("PLAYPAL", PU_CACHE));
}

/// @brief Closes the display. Does nothing on the ESP32. \n
/// Zamyka ekran. Na ESP32 nic nie robi.
void I_ShutdownGraphics(void)
{
}

/**
 * @brief Sets the palette, including brightness correction. \n
 *        Ustawia paletę z uwzględnieniem korekcji jasności.
 *
 * @param[in] doompalette 256 colors, 3 bytes each. \n
 *                        256 kolorów po 3 bajty.
 */
void I_SetPalette(byte *doompalette)
{
    for (int i = 0; i < 256 * 3; i++)
    {
        palette[i] = gammatable[usegamma][doompalette[i]];
    }
    port_video_palette(palette);
}

/**
 * @brief Finds the palette color closest to the given one. \n
 *        Szuka w palecie koloru najbliższego podanemu.
 *
 * @param[in] r Red, 0-255. \n
 *              Czerwony, 0-255.
 * @param[in] g Green, 0-255. \n
 *              Zielony, 0-255.
 * @param[in] b Blue, 0-255. \n
 *              Niebieski, 0-255.
 * @return      Color number. \n
 *              Numer koloru.
 */
int I_GetPaletteIndex(int r, int g, int b)
{
    int best = 0;
    int best_diff = INT_MAX;

    for (int i = 0; i < 256 && best_diff > 0; i++)
    {
        int dr = r - palette[i * 3];
        int dg = g - palette[i * 3 + 1];
        int db = b - palette[i * 3 + 2];
        int diff = dr * dr + dg * dg + db * db;

        if (diff < best_diff)
        {
            best = i;
            best_diff = diff;
        }
    }
    return best;
}

/**
 * @brief Sends the finished frame to the display and prints statistics every 5 seconds. \n
 *        Wysyła gotową klatkę na ekran i co 5 sekund wypisuje statystyki.
 */
void I_FinishUpdate(void)
{
    static int frames;
    static int last_report;
    int now;

    port_video_frame(I_VideoBuffer);

    frames++;
    now = I_GetTimeMS();
    if (now - last_report >= 5000)
    {
        printf("Game: %.1f fps, free game memory: %i KB\n",
               frames * 1000.0f / (now - last_report), Z_FreeMemory() / 1024);
        port_log_status();
        frames = 0;
        last_report = now;
    }
}

/**
 * @brief Called at the beginning of every game tic. Reads the input. \n
 *        Wołana na początku każdego kroku gry. Odczytuje wejście.
 */
void I_StartTic(void)
{
    I_UpdateInput();
}

/**
 * @brief Copies the current picture. \n
 *        Kopiuje bieżący obraz.
 *
 * @param[out] scr Place for 320x200 pixels. \n
 *                 Miejsce na 320x200 pikseli.
 */
void I_ReadScreen(pixel_t *scr)
{
    memcpy(scr, I_VideoBuffer, SCREENWIDTH * SCREENHEIGHT * sizeof(*scr));
}

/**
 * @brief Registers display settings in the configuration file. \n
 *        Rejestruje ustawienia obrazu w pliku konfiguracji.
 */
void I_BindVideoVariables(void)
{
    M_BindIntVariable("usegamma", &usegamma);
}

// ---------- Window, mouse and screensaver / Okno, mysz i wygaszacz ekranu ----------

/// @brief Called at the beginning of a frame. Does nothing on the ESP32. \n
/// Wołana na początku klatki. Na ESP32 nic nie robi.
void I_StartFrame(void) {}

/// @brief Prepares the picture without showing it. Does nothing on the ESP32. \n
/// Przygotowuje obraz bez pokazywania go. Na ESP32 nic nie robi.
void I_UpdateNoBlit(void) {}

/// @brief Shows the disk icon while loading. Does nothing on the ESP32. \n
/// Pokazuje ikonę dysku podczas wczytywania. Na ESP32 nic nie robi.
void I_BeginRead(void) {}

/// @brief Checks the display options of the command line. Does nothing on the ESP32. \n
/// Sprawdza opcje obrazu z wiersza poleceń. Na ESP32 nic nie robi.
void I_GraphicsCheckCommandLine(void) {}

/// @brief Checks whether the program works as a screensaver. Does nothing on the ESP32. \n
/// Sprawdza, czy program działa jako wygaszacz ekranu. Na ESP32 nic nie robi.
void I_CheckIsScreensaver(void) {}

/// @brief Shows the frame rate as dots. Does nothing on the ESP32. \n
/// Pokazuje liczbę klatek jako kropki. Na ESP32 nic nie robi.
void I_DisplayFPSDots(boolean dots_on) {}

/// @brief Turns on the disk icon. Does nothing on the ESP32. \n
/// Włącza ikonę dysku. Na ESP32 nic nie robi.
void I_EnableLoadingDisk(int xoffs, int yoffs) {}

/// @brief Sets the function that decides when to capture the mouse. Does nothing on the ESP32. \n
/// Ustawia funkcję, która decyduje, kiedy przejąć mysz. Na ESP32 nic nie robi.
void I_SetGrabMouseCallback(grabmouse_callback_t func) {}

/// @brief Sets the window title. Does nothing on the ESP32. \n
/// Ustawia tytuł okna. Na ESP32 nic nie robi.
void I_SetWindowTitle(const char *title) {}

/// @brief Shows the window title. Does nothing on the ESP32. \n
/// Pokazuje tytuł okna. Na ESP32 nic nie robi.
void I_InitWindowTitle(void) {}

/// @brief Shows the window icon. Does nothing on the ESP32. \n
/// Pokazuje ikonę okna. Na ESP32 nic nie robi.
void I_InitWindowIcon(void) {}

/// @brief Sets the window icon. Does nothing on the ESP32. \n
/// Ustawia ikonę okna. Na ESP32 nic nie robi.
void I_RegisterWindowIcon(const unsigned int *icon, int width, int height) {}

// ---------- 640x480 startup screen / Ekran startowy 640x480 ----------
// It does not fit on the display, so it is skipped.
// Nie mieści się na wyświetlaczu, więc jest pomijany.

/// @brief Turns on the 640x480 mode. Always returns false, so the engine skips this screen. \n
/// Włącza tryb 640x480. Zawsze zwraca false, więc silnik pomija ten ekran.
boolean I_SetVideoModeHR(void) { return false; }

/// @brief Checks whether the player wants to interrupt the startup. Always returns false. \n
/// Sprawdza, czy gracz chce przerwać start. Zawsze zwraca false.
boolean I_CheckAbortHR(void) { return false; }

/// @brief Leaves the 640x480 mode. Does nothing on the ESP32. \n
/// Wychodzi z trybu 640x480. Na ESP32 nic nie robi.
void I_UnsetVideoModeHR(void) {}

/// @brief Sets the window title of the startup screen. Does nothing on the ESP32. \n
/// Ustawia tytuł okna ekranu startowego. Na ESP32 nic nie robi.
void I_SetWindowTitleHR(const char *title) {}

/// @brief Clears the startup screen. Does nothing on the ESP32. \n
/// Czyści ekran startowy. Na ESP32 nic nie robi.
void I_ClearScreenHR(void) {}

/// @brief Draws a part of the startup screen. Does nothing on the ESP32. \n
/// Rysuje fragment ekranu startowego. Na ESP32 nic nie robi.
void I_SlamBlockHR(int x, int y, int w, int h, const byte *src) {}

/// @brief Draws the whole startup screen. Does nothing on the ESP32. \n
/// Rysuje cały ekran startowy. Na ESP32 nic nie robi.
void I_SlamHR(const byte *buffer) {}

/// @brief Prepares the palette of the startup screen. Does nothing on the ESP32. \n
/// Przygotowuje paletę ekranu startowego. Na ESP32 nic nie robi.
void I_InitPaletteHR(void) {}

/// @brief Sets the palette of the startup screen. Does nothing on the ESP32. \n
/// Ustawia paletę ekranu startowego. Na ESP32 nic nie robi.
void I_SetPaletteHR(const byte *pal) {}

/// @brief Changes the palette of the startup screen smoothly. Does nothing on the ESP32. \n
/// Płynnie zmienia paletę ekranu startowego. Na ESP32 nic nie robi.
void I_FadeToPaletteHR(const byte *pal) {}

/// @brief Blacks out the startup screen. Does nothing on the ESP32. \n
/// Wygasza ekran startowy. Na ESP32 nic nie robi.
void I_BlackPaletteHR(void) {}
