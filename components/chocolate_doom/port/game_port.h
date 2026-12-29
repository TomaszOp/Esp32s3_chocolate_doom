/**
 * @file
 * @brief Boundary between the game engine (Hexen, Heretic, Doom or Strife) and the hardware. \n
 *        Granica między silnikiem gry (Hexen, Heretic, Doom albo Strife) a sprzętem.
 *
 * The functions whose names start with port are provided by the program (src directory), those
 * starting with game by the engine.
 *
 * Funkcje o nazwach zaczynających się od port dostarcza program (katalog src), a od game silnik.
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if !defined(GAME_HEXEN) && !defined(GAME_HERETIC) && !defined(GAME_DOOM) \
    && !defined(GAME_STRIFE) && !defined(GAME_MULTILOADER)
#error "The game is not set, see CMakeLists.txt in the project directory"
#endif

/// @brief Name of the game compiled into the program or of the program that selects games. \n
/// Nazwa gry wkompilowanej w program albo programu, który wybiera gry.
#if defined(GAME_HERETIC)
#define GAME_NAME   "Heretic"
#elif defined(GAME_DOOM2)
#define GAME_NAME   "Doom II"
#elif defined(GAME_TNT)
#define GAME_NAME   "TNT: Evilution"
#elif defined(GAME_PLUTONIA)
#define GAME_NAME   "The Plutonia Experiment"
#elif defined(GAME_FREEDOOM1)
#define GAME_NAME   "Freedoom: Phase 1"
#elif defined(GAME_FREEDOOM2)
#define GAME_NAME   "Freedoom: Phase 2"
#elif defined(GAME_HACX)
#define GAME_NAME   "Hacx"
#elif defined(GAME_DOOM)
#define GAME_NAME   "Doom"
#elif defined(GAME_STRIFE)
#define GAME_NAME   "Strife"
#elif defined(GAME_MULTILOADER)
#define GAME_NAME   "Multiloader"
#else
#define GAME_NAME   "Hexen"
#endif

// ---------- Startup / Uruchomienie ----------

/**
 * @brief Runs the main game loop. Does not return. \n
 *        Uruchamia główną pętlę gry. Nie wraca.
 *
 * @param[in] wad_path Path of the game WAD. \n
 *                     Ścieżka do WAD-u gry.
 * @param[in] data_dir Directory for saved games and settings. \n
 *                     Katalog na zapisy gry i ustawienia.
 */
void game_run(const char *wad_path, const char *data_dir);

/**
 * @brief Reads quickly from the SD card into any memory. \n
 *        Szybko czyta z karty SD do dowolnej pamięci.
 *
 * @param[in] fd      File descriptor. \n
 *                    Deskryptor pliku.
 * @param[in] offset  Position in the file. \n
 *                    Położenie w pliku.
 * @param[out] buffer Place for the data. \n
 *                    Miejsce na dane.
 * @param[in] len     Number of bytes. \n
 *                    Liczba bajtów.
 * @return            Number of bytes read. \n
 *                    Liczba przeczytanych bajtów.
 */
size_t game_file_read(int fd, uint32_t offset, void *buffer, size_t len);

// ---------- System ----------

/**
 * @brief Returns the time since startup. \n
 *        Zwraca czas od startu.
 *
 * @return Time in milliseconds. \n
 *         Czas w milisekundach.
 */
uint32_t port_time_ms(void);

/**
 * @brief Pauses the current task. \n
 *        Wstrzymuje bieżące zadanie.
 *
 * @param[in] ms Time in milliseconds. \n
 *               Czas w milisekundach.
 */
void port_sleep_ms(int ms);

/**
 * @brief Allocates one large block for the game memory. \n
 *        Przydziela jeden duży blok na pamięć gry.
 *
 * @param[out] size Block size in bytes. \n
 *                  Rozmiar bloku w bajtach.
 * @return          Block address or NULL when there is not enough memory. \n
 *                  Adres bloku albo NULL, gdy brakuje pamięci.
 */
void *port_alloc_zone(int *size);

/**
 * @brief Stops the game and repeats the error in the log. Does not return. \n
 *        Zatrzymuje grę i powtarza błąd w logu. Nie wraca.
 *
 * @param[in] message Error description. \n
 *                    Opis błędu.
 */
void port_fatal_error(const char *message) __attribute__((noreturn));

/**
 * @brief Called when the player quits the game. Restarts the device. \n
 *        Wołana, gdy gracz kończy grę. Restartuje urządzenie.
 */
void port_quit(void) __attribute__((noreturn));

/**
 * @brief Called every 5 seconds during the game to print additional log entries. \n
 *        Wołana co 5 sekund w trakcie gry, wypisuje dodatkowe wpisy w logu.
 */
void port_log_status(void);

/**
 * @brief Returns the address of the lump data in flash. \n
 *        Zwraca adres danych lumpa we flash.
 *
 * @param[in] lump Lump number. \n
 *                 Numer lumpa.
 * @return         Data address or NULL when the lump must be read from the card. \n
 *                 Adres danych albo NULL, gdy lump trzeba czytać z karty.
 */
const uint8_t *port_flash_lump(int lump);

// ---------- Picture / Obraz ----------

/**
 * @brief Shows a frame. The data is copied before the function returns. \n
 *        Pokazuje klatkę. Dane są kopiowane przed powrotem z funkcji.
 *
 * @param[in] pixels 320x200 picture, 8 bits per pixel. \n
 *                   Obraz 320x200, 8 bitów na piksel.
 */
void port_video_frame(const uint8_t *pixels);

/**
 * @brief Sets the palette. \n
 *        Ustawia paletę.
 *
 * @param[in] rgb 256 colors, 3 bytes (red, green, blue) each. \n
 *                256 kolorów po 3 bajty (czerwony, zielony, niebieski).
 */
void port_video_palette(const uint8_t *rgb);

// ---------- Input / Wejście ----------

/// @brief Buttons. The number is also the bit number in the button mask. \n
/// Przyciski. Numer to także numer bitu w masce przycisków.
enum {
    /// @brief Forward, up in the menu. \n
    /// Naprzód, w menu w górę.
    PORT_BTN_UP,
    /// @brief Backward, down in the menu. \n
    /// Do tyłu, w menu w dół.
    PORT_BTN_DOWN,
    /// @brief Turn left. \n
    /// Obrót w lewo.
    PORT_BTN_LEFT,
    /// @brief Turn right. \n
    /// Obrót w prawo.
    PORT_BTN_RIGHT,
    /// @brief Fire, select in the menu. \n
    /// Strzał, w menu wybór.
    PORT_BTN_FIRE,
    /// @brief Open doors, back in the menu. \n
    /// Otwieranie drzwi, w menu cofnij.
    PORT_BTN_USE,
    /// @brief Jump, in Heretic fly up, not used in Doom. \n
    /// Skok, w Hereticu lot w górę, w Doomie nieużywany.
    PORT_BTN_JUMP,
    /// @brief While held, left and right step sideways. \n
    /// Trzymany: lewo i prawo to krok w bok.
    PORT_BTN_STRAFE,
    /// @brief Next weapon. \n
    /// Następna broń.
    PORT_BTN_WEAPON,
    /// @brief Next inventory item, in Doom previous weapon. \n
    /// Następny przedmiot, w Doomie poprzednia broń.
    PORT_BTN_INV_NEXT,
    /// @brief Use the selected item, not used in Doom. \n
    /// Użycie wybranego przedmiotu, w Doomie nieużywany.
    PORT_BTN_INV_USE,
    /// @brief Menu, together with STRAFE the map. \n
    /// Menu, razem ze STRAFE mapa.
    PORT_BTN_MENU,
    /// @brief Fly down in Heretic, current mission in Strife. Not used in other games. \n
    /// Lot w dół w Hereticu, bieżąca misja w Strife. W innych grach nieużywany.
    PORT_BTN_FLY_DOWN,
    /// @brief Number of buttons. \n
    /// Liczba przycisków.
    PORT_BTN_COUNT
};

/**
 * @brief Returns the pressed buttons from all sources: GPIO and the web page. \n
 *        Zwraca wciśnięte przyciski ze wszystkich źródeł: GPIO i strony WWW.
 *
 * @return Button mask, bit n = button n. \n
 *         Maska przycisków, bit n = przycisk n.
 */
uint32_t port_buttons(void);

/**
 * @brief Returns the turning speed set with the analog stick on the web page. \n
 *        Zwraca prędkość obrotu ustawioną analogową gałką na stronie WWW.
 *
 * Call it after port_buttons(), it refers to the same state. When it returns true, turning comes from
 * speed, and the LEFT and RIGHT buttons are only for the menu and for stepping sideways.
 *
 * Wołać po port_buttons(), dotyczy tego samego stanu. Gdy zwraca true, obrót bierze się ze speed, a
 * przyciski LEFT i RIGHT służą tylko w menu i do kroku w bok.
 *
 * @param[out] speed From -100 (left) to 100 (right). \n
 *                   Od -100 (w lewo) do 100 (w prawo).
 * @return           false when the stick is not used. \n
 *                   false, gdy gałka nie jest używana.
 */
bool port_turn(int *speed);

/**
 * @brief Reads the next character from the terminal (serial monitor). \n
 *        Odczytuje następny znak z terminala (monitor portu szeregowego).
 *
 * @return Character or -1 when there is none. \n
 *         Znak albo -1, gdy go nie ma.
 */
int port_read_char(void);

// ---------- Sound / Dźwięk ----------

/// @brief Sampling rate of sound and music in Hz. \n
/// Częstotliwość próbkowania dźwięku i muzyki w Hz.
#define GAME_SOUND_RATE    22050

/**
 * @brief Mixes the next samples of sound effects. Called from the audio task. \n
 *        Miksuje kolejne próbki efektów dźwiękowych. Wołana z zadania dźwięku.
 *
 * @param[out] out    Place for 16-bit mono samples. \n
 *                    Miejsce na 16-bitowe próbki mono.
 * @param[in] samples Number of samples. \n
 *                    Liczba próbek.
 */
void game_sound_mix(int16_t *out, int samples);

/**
 * @brief Takes the lock between the game and the audio task. \n
 *        Zajmuje blokadę między grą a zadaniem dźwięku.
 */
void port_sound_lock(void);

/**
 * @brief Releases the lock taken by port_sound_lock(). \n
 *        Zwalnia blokadę zajętą przez port_sound_lock().
 */
void port_sound_unlock(void);

// ---------- Music / Muzyka ----------

/**
 * @brief Computes the next samples of music. Called from the music task. \n
 *        Liczy kolejne próbki muzyki. Wołana z zadania muzyki.
 *
 * @param[out] out    Place for 16-bit mono samples. \n
 *                    Miejsce na 16-bitowe próbki mono.
 * @param[in] samples Number of samples. \n
 *                    Liczba próbek.
 */
void game_music_render(int16_t *out, int samples);

/**
 * @brief Checks whether music should be played. \n
 *        Sprawdza, czy grać muzykę.
 *
 * @return false when music is switched off in config.h or sound does not work. \n
 *         false, gdy muzyka jest wyłączona w config.h albo dźwięk nie działa.
 */
bool port_music_enabled(void);

/**
 * @brief Starts the music task. From now on it calls game_music_render(). \n
 *        Uruchamia zadanie muzyki. Od tej chwili woła ono game_music_render().
 */
void port_music_start(void);

/**
 * @brief Takes the lock between the game and the music task. The same task may take it many times.
 *        \n
 *        Zajmuje blokadę między grą a zadaniem muzyki. To samo zadanie może ją brać wielokrotnie.
 */
void port_music_lock(void);

/**
 * @brief Releases the lock taken by port_music_lock(). \n
 *        Zwalnia blokadę zajętą przez port_music_lock().
 */
void port_music_unlock(void);
