/**
 * @file
 * @brief Buttons and terminal keyboard. Replaces i_input.c and i_joystick.c of the engine. \n
 *        Przyciski i klawiatura terminala. Zamiennik i_input.c i i_joystick.c silnika.
 *
 * The buttons pretend to be a joystick, because the menu of every game fully supports one, including naming
 * saved games.
 *
 * Przyciski udają joystick, bo menu każdej gry obsługuje go w całości, razem z nadawaniem nazw zapisom
 * gry.
 */

#include <math.h>
#include "d_event.h"
#include "doomkeys.h"
#include "doomtype.h"
#if defined(GAME_HERETIC)
#include "doomdef.h"
#elif defined(GAME_DOOM)
#include "doomstat.h"
#include "f_finale.h"
#elif defined(GAME_STRIFE)
#include "doomstat.h"
#include "p_saveg.h"
#else
#include "h2def.h"
#endif
#include "game_port.h"
#include "i_input.h"
#include "i_input_esp.h"
#include "i_joystick.h"
#include "i_settings_esp.h"
#include "i_system.h"
#include "i_timer.h"
#include "i_video.h"
#include "m_controls.h"
#include "m_fixed.h"

#if defined(GAME_DOOM) || defined(GAME_STRIFE)
/// @brief Menu visible, under the name used by Hexen and Heretic. \n
/// Widoczne menu, pod nazwą używaną w Hexenie i Hereticu.
#define MenuActive  menuactive
/// @brief true = Hexen or Heretic asks a question and its menu is not active then. In Doom and Strife
/// the menu stays active. \n
/// true = Hexen albo Heretic zadaje pytanie, a menu nie jest wtedy aktywne. W Doomie i Strife menu
/// pozostaje aktywne.
#define askforquit  false
#endif

/// @brief Returns 1 when the button with the given number is in the mask, otherwise 0. \n
/// Zwraca 1, gdy przycisk o podanym numerze jest w masce, w przeciwnym razie 0.
#define PRESSED(buttons, id)    (((buttons) >> (id)) & 1)

/// @brief Mask of the direction buttons. \n
/// Maska przycisków kierunku.
#define DIRECTIONS  (1 << PORT_BTN_UP | 1 << PORT_BTN_DOWN | 1 << PORT_BTN_LEFT | 1 << PORT_BTN_RIGHT)

/// @brief Joystick button numbers seen by the game. \n
/// Numery przycisków joysticka widziane przez grę.
enum
{
    /// @brief Fire. \n
    /// Strzał.
    JOY_FIRE,
    /// @brief Use, open doors. \n
    /// Użycie, otwieranie drzwi.
    JOY_USE,
    /// @brief Jump, in Heretic fly up. \n
    /// Skok, w Hereticu lot w górę.
    JOY_JUMP,
    /// @brief Step sideways. \n
    /// Krok w bok.
    JOY_STRAFE,
    /// @brief Next weapon. \n
    /// Następna broń.
    JOY_WEAPON,
    /// @brief Next inventory item, in Doom previous weapon. \n
    /// Następny przedmiot, w Doomie poprzednia broń.
    JOY_INV_NEXT,
    /// @brief Use the selected item. \n
    /// Użycie wybranego przedmiotu.
    JOY_INV_USE,
    /// @brief Menu. \n
    /// Menu.
    JOY_MENU,
    /// @brief Map. \n
    /// Mapa.
    JOY_MAP,
    /// @brief Fly down, only in Heretic. \n
    /// Lot w dół, tylko w Hereticu.
    JOY_FLY_DOWN
};

/// @brief How long a key from the terminal is held, in milliseconds. The terminal does not send key
/// releases. \n
/// Jak długo klawisz z terminala jest trzymany, w milisekundach. Terminal nie wysyła puszczenia
/// klawisza.
#define KEY_HOLD_MS     200

/// @brief Mouse setting required by the engine, not used. \n
/// Ustawienie myszy wymagane przez silnik, nieużywane.
float mouse_acceleration = 1.0f;

/// @brief Mouse setting required by the engine, not used. \n
/// Ustawienie myszy wymagane przez silnik, nieużywane.
int mouse_threshold = 0;

/// @brief Keyboard setting required by the engine, not used. \n
/// Ustawienie klawiatury wymagane przez silnik, nieużywane.
int vanilla_keyboard_mapping = true;

/// @brief 1 = the event being sent has analog values, 0 = only directions. UpdateButtons() sets it. \n
/// 1 = wysyłane zdarzenie ma wartości analogowe, 0 = tylko kierunki. Ustawia je UpdateButtons().
int use_analog = 0;

/// @brief Analog sensitivity of turning, required by the engine. \n
/// Analogowa czułość obrotu, wymagana przez silnik.
int joystick_turn_sensitivity = 10;

/// @brief Analog sensitivity of movement, required by the engine. \n
/// Analogowa czułość ruchu, wymagana przez silnik.
int joystick_move_sensitivity = 10;

/// @brief Analog sensitivity of looking up and down, required by the engine. \n
/// Analogowa czułość patrzenia w górę i w dół, wymagana przez silnik.
int joystick_look_sensitivity = 10;

/// @brief Terminal key held now, 0 = none. \n
/// Trzymany teraz klawisz z terminala, 0 = żaden.
static int held_key;

/// @brief Time when held_key is released, in milliseconds. \n
/// Czas puszczenia held_key, w milisekundach.
static int held_until;

/**
 * @brief Tells the game which joystick button does what. \n
 *        Ustala, co robi w grze każdy przycisk joysticka.
 */
void I_InitJoystick(void)
{
    joybfire = JOY_FIRE;
    joybuse = JOY_USE;
#if defined(GAME_HERETIC)
    joybflyup = JOY_JUMP;
    joybflydown = JOY_FLY_DOWN;
#elif defined(GAME_HEXEN) || defined(GAME_STRIFE)
    joybjump = JOY_JUMP;
#endif
    joybstrafe = JOY_STRAFE;
    joybnextweapon = JOY_WEAPON;
#ifdef GAME_DOOM
    joybprevweapon = JOY_INV_NEXT;
#else
    joybinvright = JOY_INV_NEXT;
    joybuseartifact = JOY_INV_USE;
#endif
    joybmenu = JOY_MENU;
    joybautomap = JOY_MAP;

    // Numer spoza zakresu oznacza dla gry staly bieg.
    joybspeed = 20;
}

/**
 * @brief Sends a keyboard event to the game. \n
 *        Wysyła do gry zdarzenie klawiatury.
 *
 * @param[in] type ev_keydown or ev_keyup. \n
 *                 ev_keydown albo ev_keyup.
 * @param[in] key  Key code of the game. \n
 *                 Kod klawisza w grze.
 */
static void PostKey(evtype_t type, int key)
{
    event_t ev = { .type = type, .data1 = key };

    if (type == ev_keydown && key >= ' ' && key < 0x7f)
    {
        ev.data2 = ev.data3 = key;
    }
    D_PostEvent(&ev);
}

#ifdef GAME_STRIFE
/// @brief Greater than 0 = the player is typing a name (m_menu.c). \n
/// Większe od 0 = gracz wpisuje nazwę (m_menu.c).
extern int saveStringEnter;

/// @brief Number of the name being typed (m_menu.c). \n
/// Numer wpisywanej nazwy (m_menu.c).
extern int quickSaveSlot;

/// @brief Names of the characters, one for each saved game (m_menu.c). \n
/// Nazwy postaci, po jednej na zapis gry (m_menu.c).
extern char savegamestrings[10][SAVESTRINGSIZE];

/// @brief true = typing of a name has just started. \n
/// true = właśnie zaczęło się wpisywanie nazwy.
static boolean name_started;

/**
 * @brief Types a name for the player when the field is empty. \n
 *        Wpisuje nazwę za gracza, gdy pole jest puste.
 *
 * Strife does not start a new game without the name of the character, and there is no keyboard. FIRE
 * accepts the name.
 *
 * Strife nie zaczyna nowej gry bez nazwy postaci, a klawiatury nie ma. STRZAŁ zatwierdza nazwę.
 */
static void TypeDefaultName(void)
{
    char name[] = "PLAYER 1";

    if (!name_started)
    {
        return;
    }
    name_started = false;
    if (!saveStringEnter || savegamestrings[quickSaveSlot][0] != '\0')
    {
        return;
    }
    name[sizeof(name) - 2] += quickSaveSlot;
    for (const char *c = name; *c != '\0'; c++)
    {
        PostKey(ev_keydown, *c);
        PostKey(ev_keyup, *c);
    }
}

/**
 * @brief Handles the buttons that Strife reads only from the keyboard: inventory and mission. \n
 *        Obsługuje przyciski, które Strife czyta tylko z klawiatury: przedmioty i misję.
 *
 * @param[in] b Buttons pressed in the game, 0 in the menu. \n
 *              Przyciski wciśnięte w grze, w menu 0.
 */
static void UpdateStrifeKeys(uint32_t b)
{
    static uint32_t last;
    const player_t *player = &players[consoleplayer];
    uint32_t changed = b ^ last;

    last = b;
    if (PRESSED(changed & b, PORT_BTN_INV_NEXT))
    {
        // Jeden przycisk musi wystarczyc, wiec po ostatnim przedmiocie jest znowu pierwszy.
        int key = player->inventorycursor < player->numinventory - 1 ? key_invright : key_invhome;

        PostKey(ev_keydown, key);
        PostKey(ev_keyup, key);
    }
    if (PRESSED(changed, PORT_BTN_INV_USE))
    {
        PostKey(PRESSED(b, PORT_BTN_INV_USE) ? ev_keydown : ev_keyup, key_invuse);
    }
    if (PRESSED(changed, PORT_BTN_FLY_DOWN))
    {
        // Okno z opisem misji jest widoczne, dopoki klawisz jest trzymany.
        PostKey(PRESSED(b, PORT_BTN_FLY_DOWN) ? ev_keydown : ev_keyup, key_mission);
    }
}
#endif

/**
 * @brief Converts the turning speed to the position of the analog axis. \n
 *        Zamienia prędkość obrotu na położenie osi analogowej.
 *
 * The engine raises the axis position to the third power. The cube root cancels this, because the web
 * page has already applied its own curve.
 *
 * Silnik podnosi położenie osi do trzeciej potęgi. Pierwiastek trzeciego stopnia to znosi, bo strona WWW
 * zastosowała już własną krzywą.
 *
 * @param[in] speed Speed from -100 to 100. \n
 *                  Prędkość od -100 do 100.
 * @return          Position from -FRACUNIT to FRACUNIT. \n
 *                  Położenie od -FRACUNIT do FRACUNIT.
 */
static int TurnAxis(int speed)
{
    return lroundf(cbrtf(speed / 100.0f) * FRACUNIT);
}

/**
 * @brief Reads the buttons and sends them to the game as a joystick event. \n
 *        Odczytuje przyciski i wysyła je do gry jako zdarzenie joysticka.
 */
static void UpdateButtons(void)
{
    static uint32_t last;
    static uint32_t pressed;    // wcisniete od ostatniego zdarzenia, jeszcze niewyslane
    static uint32_t ignored;    // trzymane przy zamykaniu menu, pomijane w grze do puszczenia
    static boolean was_active;
    uint32_t b = port_buttons();
    int turn;
    boolean stick = port_turn(&turn);
    boolean title = !MenuActive && !askforquit && (demoplayback || gamestate == GS_DEMOSCREEN);
    boolean map;
    event_t ev = { .type = ev_joystick };

    pressed = (pressed | (b & ~last)) & b;
    last = b;
    // Bez tego trzymany jeszcze MENU od razu otwieralby menu, ktore wlasnie zamknal.
    ignored = MenuActive ? b & ~DIRECTIONS : ignored & b;

    // Po puszczeniu wszystkich przyciskow trzeba wyslac jeszcze jedno, puste zdarzenie.
    if (b == 0 && turn == 0 && !was_active)
    {
        return;
    }
    // Menu ustawia joywait, zeby trzymany kierunek nie przewijal go za szybko.
    if (joywait >= I_GetTime())
    {
        return;
    }
    was_active = b != 0 || turn != 0;

    if (title)
    {
        // Na ekranie tytulowym i w pokazie menu otwiera dowolny przycisk, ale nie wtedy, gdy gra czeka
        // na odpowiedz: otwarte wtedy menu nie reaguje juz na nic.
        b = pressed != 0 ? 1 << PORT_BTN_MENU : 0;
    }
    else if (MenuActive)
    {
        if (PRESSED(pressed, PORT_BTN_MENU))
        {
            PostKey(ev_keydown, KEY_ESCAPE);
            PostKey(ev_keyup, KEY_ESCAPE);
            pressed = 0;
            return;
        }
        // Przytrzymany przycisk wybiera tylko raz, powtarzaja sie same kierunki.
        b &= pressed | DIRECTIONS;
    }
    else
    {
        b &= ~ignored;
    }
#ifdef GAME_DOOM
    // Przeglad potworow na koncu Dooma II czeka na klawisz, a strzal z joysticka zaczyna go od nowa.
    static boolean cast;
    const uint32_t shoot = 1 << PORT_BTN_FIRE | 1 << PORT_BTN_USE;

    if (gamestate != GS_FINALE || MenuActive)
    {
        cast = false;
    }
    else
    {
        if (pressed & shoot)
        {
            event_t key = { .type = ev_keydown, .data1 = KEY_ENTER };

            cast = F_Responder(&key);
        }
        if (cast)
        {
            b &= ~shoot;
        }
    }
#endif
#ifdef GAME_STRIFE
    UpdateStrifeKeys(title || MenuActive ? 0 : b);
#endif
    pressed = 0;
    map = PRESSED(b, PORT_BTN_STRAFE) && PRESSED(b, PORT_BTN_MENU);

    ev.data1 = PRESSED(b, PORT_BTN_FIRE) << JOY_FIRE
             | PRESSED(b, PORT_BTN_USE) << JOY_USE
             | PRESSED(b, PORT_BTN_JUMP) << JOY_JUMP
             | PRESSED(b, PORT_BTN_STRAFE) << JOY_STRAFE
             | PRESSED(b, PORT_BTN_WEAPON) << JOY_WEAPON
             | PRESSED(b, PORT_BTN_INV_NEXT) << JOY_INV_NEXT
             | PRESSED(b, PORT_BTN_INV_USE) << JOY_INV_USE
             | (PRESSED(b, PORT_BTN_MENU) && !map) << JOY_MENU
             | map << JOY_MAP
             | PRESSED(b, PORT_BTN_FLY_DOWN) << JOY_FLY_DOWN;
    ev.data2 = PRESSED(b, PORT_BTN_RIGHT) - PRESSED(b, PORT_BTN_LEFT);
    ev.data3 = PRESSED(b, PORT_BTN_DOWN) - PRESSED(b, PORT_BTN_UP);
    ev.data6 = PRESSED(b, PORT_BTN_UP) * JOY_DIR_UP
             | PRESSED(b, PORT_BTN_DOWN) * JOY_DIR_DOWN
             | PRESSED(b, PORT_BTN_LEFT) * JOY_DIR_LEFT
             | PRESSED(b, PORT_BTN_RIGHT) * JOY_DIR_RIGHT;

    // Galka na stronie: plynny obrot, a chodzenie z pelna predkoscia. W menu i przy kroku w bok zostaja
    // same kierunki.
    use_analog = stick && !title && !MenuActive && !askforquit && !PRESSED(b, PORT_BTN_STRAFE);
    if (use_analog)
    {
        ev.data2 = TurnAxis(turn);
        ev.data3 *= FRACUNIT;
    }
    D_PostEvent(&ev);
}

/**
 * @brief Converts a terminal character to a key code of the game. \n
 *        Zamienia znak z terminala na kod klawisza w grze.
 *
 * @param[in] c Character. \n
 *              Znak.
 * @return      Key code. \n
 *              Kod klawisza.
 */
static int TranslateChar(int c)
{
#ifdef GAME_STRIFE
    // Podczas wpisywania nazwy litery maja zostac literami.
    if (saveStringEnter && c >= ' ' && c < 0x7f)
    {
        return c;
    }
#endif
    switch (c)
    {
        case '\r':
        case '\n': return KEY_ENTER;
        case 0x08:
        case 0x7f: return KEY_BACKSPACE;
        case '\t': return KEY_TAB;
        case 'f':  return key_fire;
#if defined(GAME_HERETIC)
        case 'j':  return key_flyup;
        case 'k':  return key_flydown;
#elif defined(GAME_HEXEN) || defined(GAME_STRIFE)
        case 'j':  return key_jump;
#endif
#ifdef GAME_STRIFE
        case '[':  return key_invleft;
        case ']':  return key_invright;
#endif
        default:   return c;
    }
}

/**
 * @brief Presses a key and holds it for KEY_HOLD_MS. \n
 *        Wciska klawisz i trzyma go przez KEY_HOLD_MS.
 *
 * @param[in] key Key code. \n
 *                Kod klawisza.
 * @param[in] now Current time in milliseconds. \n
 *                Bieżący czas w milisekundach.
 */
static void PressKey(int key, int now)
{
    if (held_key != 0 && key != held_key)
    {
        PostKey(ev_keyup, held_key);
    }
    PostKey(ev_keydown, key);
    held_key = key;
    held_until = now + KEY_HOLD_MS;
}

/**
 * @brief Reads characters from the terminal and turns them into keys. \n
 *        Odczytuje znaki z terminala i zamienia je na klawisze.
 */
static void UpdateTerminal(void)
{
    static int esc_state;       // 0: nic, 1: po ESC, 2: po ESC [
    static int esc_time;
    static int last_char;
    int now = I_GetTimeMS();
    int c;

    // Trzeba odczytac wszystko, bo trzymana strzalka wysyla znaki szybciej,
    // niz gra liczy klatki, i ruch trwalby jeszcze po jej puszczeniu.
    while ((c = port_read_char()) >= 0)
    {
        // Terminal wysyla Enter jako CR LF, a to jedno wcisniecie.
        boolean second_half = c == '\n' && last_char == '\r';

        last_char = c;
        if (second_half)
        {
            continue;
        }
        if (esc_state == 1 && c == '[')
        {
            esc_state = 2;
        }
        else if (esc_state == 2)
        {
            esc_state = 0;
            switch (c)
            {
                case 'A': PressKey(KEY_UPARROW, now); break;
                case 'B': PressKey(KEY_DOWNARROW, now); break;
                case 'C': PressKey(KEY_RIGHTARROW, now); break;
                case 'D': PressKey(KEY_LEFTARROW, now); break;
            }
        }
        else if (c == 0x1b)
        {
            esc_state = 1;
            esc_time = now;
        }
        else
        {
            esc_state = 0;
            PressKey(TranslateChar(c), now);
        }
    }

    // Samo ESC bez dalszych znakow to klawisz Escape, a nie strzalka.
    if (esc_state == 1 && now - esc_time > 50)
    {
        esc_state = 0;
        PressKey(KEY_ESCAPE, now);
    }
    if (held_key != 0 && now >= held_until)
    {
        PostKey(ev_keyup, held_key);
        held_key = 0;
    }
}

void I_UpdateInput(void)
{
#ifdef GAME_STRIFE
    TypeDefaultName();
#endif
    UpdateButtons();
    UpdateTerminal();
    I_SaveChangedSettings();
}

/// @brief Closes the joystick. Does nothing on the ESP32. \n
/// Zamyka joystick. Na ESP32 nic nie robi.
void I_ShutdownJoystick(void) {}

/// @brief Reads the joystick. I_UpdateInput() does this work. Does nothing on the ESP32. \n
/// Odczytuje joystick. Tę pracę wykonuje I_UpdateInput(). Na ESP32 nic nie robi.
void I_UpdateJoystick(void) {}

/// @brief Registers joystick settings. Does nothing on the ESP32. \n
/// Rejestruje ustawienia joysticka. Na ESP32 nic nie robi.
void I_BindJoystickVariables(void) {}

/// @brief Registers keyboard and mouse settings. Does nothing on the ESP32. \n
/// Rejestruje ustawienia klawiatury i myszy. Na ESP32 nic nie robi.
void I_BindInputVariables(void) {}

/// @brief Starts text input. Only Strife needs it here, see TypeDefaultName(). \n
/// Zaczyna wpisywanie tekstu. Potrzebuje tego tu tylko Strife, patrz TypeDefaultName().
void I_StartTextInput(int x1, int y1, int x2, int y2)
{
#ifdef GAME_STRIFE
    name_started = true;
#endif
}

/// @brief Ends text input. Does nothing on the ESP32. \n
/// Kończy wpisywanie tekstu. Na ESP32 nic nie robi.
void I_StopTextInput(void) {}

/// @brief Vibrates the controller. Does nothing on the ESP32. \n
/// Włącza wibracje pada. Na ESP32 nic nie robi.
void I_Tactile(int on, int off, int total) {}
