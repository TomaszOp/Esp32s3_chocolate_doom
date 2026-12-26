/**
 * @file
 * @brief All settings of the board and the program are in this file. \n
 *        Wszystkie ustawienia płytki i programu są w tym pliku.
 *
 * Change the GPIO numbers to match your wiring. Do not use these GPIOs on an N16R8 module:
 * - 26-32: flash
 * - 33-37: octal PSRAM
 * - 19, 20: USB
 * - 43, 44: serial port (UART0)
 * - 0, 3, 45, 46: strapping pins, read by the chip at startup
 *
 * GPIO 38 or 48 may be used by the RGB LED on the board.
 *
 * Zmień numery GPIO na swoje. Tych GPIO nie używaj na module N16R8:
 * - 26-32: flash
 * - 33-37: oktalny PSRAM
 * - 19, 20: USB
 * - 43, 44: port szeregowy (UART0)
 * - 0, 3, 45, 46: piny startowe (strapping), czytane przez układ przy starcie
 *
 * GPIO 38 lub 48 bywa zajęte przez diodę RGB na płytce.
 */

#pragma once

// ---------- Display (SPI2) / Ekran (SPI2) ----------

// Display types for LCD_DRIVER. / Typy ekranu dla LCD_DRIVER.
#define LCD_ILI9341         1       ///< ILI9341, 320x240.
#define LCD_ST7789          2       ///< ST7789, 320x240.

/// @brief Display type: LCD_ILI9341 or LCD_ST7789. After changing it, build all games and the
/// multiloader again. \n
/// Typ ekranu: LCD_ILI9341 albo LCD_ST7789. Po zmianie skompiluj od nowa wszystkie gry i
/// multiloader.
#define LCD_DRIVER          LCD_ILI9341

#define LCD_PIN_SCLK        12      ///< SPI clock. \n
                                    ///< Zegar SPI.
#define LCD_PIN_MOSI        11      ///< SPI data to the display. \n
                                    ///< Dane SPI do ekranu.
#define LCD_PIN_CS          10      ///< Display chip select. \n
                                    ///< Wybór układu ekranu.
#define LCD_PIN_DC          9       ///< Data or command select. \n
                                    ///< Wybór: dane albo polecenie.
#define LCD_PIN_RST         14      ///< Display reset, -1 if RST is wired permanently. \n
                                    ///< Reset ekranu, -1, jeśli RST jest podłączony na stałe.
#define LCD_PIN_BL          21      ///< Backlight, -1 if wired to 3V3. \n
                                    ///< Podświetlenie, -1, jeśli jest podłączone do 3V3.
#define LCD_BL_ON_LEVEL     1       ///< Level that turns the backlight on. \n
                                    ///< Stan, który włącza podświetlenie.

/// @brief SPI clock frequency in Hz. If the picture has glitches, lower it to 20 MHz. \n
/// Częstotliwość zegara SPI w Hz. Przy zakłóceniach obrazu zmniejsz ją do 20 MHz.
#define LCD_SPI_HZ          (40 * 1000 * 1000)

/// @brief true = picture rotated by 180 degrees, for a display mounted upside down; false = normal
/// position. \n
/// true = obraz obrócony o 180 stopni, gdy ekran jest zamontowany do góry nogami; false = normalne
/// położenie.
#define LCD_ROTATE_180      true

/// @brief Offset of the picture in the memory of the display, left to right, in pixels. Needed by some
/// small modules, for example 240x280. Used only when the size is other than 320x240. \n
/// Przesunięcie obrazu w pamięci ekranu w poziomie, w pikselach. Potrzebują go niektóre małe
/// moduły, np. 240x280. Działa tylko przy rozmiarze innym niż 320x240.
#define LCD_GAP_X           0

/// @brief The same, top to bottom. \n
/// To samo w pionie.
#define LCD_GAP_Y           0

// ----- Settings of each display type / Ustawienia poszczególnych typów ekranu -----
//
// Only the block of the display chosen in LCD_DRIVER is used. If the picture is wrong, change the
// values in that block, because modules differ.
//
// Działa tylko blok ekranu wybranego w LCD_DRIVER. Jeśli obraz jest zły, zmień wartości w tym
// bloku, bo moduły różnią się między sobą.

#if LCD_DRIVER == LCD_ILI9341

/// @brief Display width in pixels, in landscape. \n
/// Szerokość ekranu w pikselach, w poziomie.
#define LCD_WIDTH           320

/// @brief Display height in pixels, in landscape. If the size is other than 320x240, the picture is
/// scaled to fit. \n
/// Wysokość ekranu w pikselach, w poziomie. Gdy rozmiar jest inny niż 320x240, obraz jest
/// skalowany do ekranu.
#define LCD_HEIGHT          240

/// @brief true = landscape. \n
/// true = poziomo.
#define LCD_SWAP_XY         true

/// @brief Mirror the picture left to right. \n
/// Odbicie obrazu lewo-prawo.
#define LCD_MIRROR_X        false

/// @brief Mirror the picture top to bottom. \n
/// Odbicie obrazu góra-dół.
#define LCD_MIRROR_Y        false

/// @brief Color order. Change it if red and blue are swapped. \n
/// Kolejność kolorów. Zmień, jeśli czerwony i niebieski są zamienione.
#define LCD_COLOR_BGR       true

/// @brief Change it if the picture looks like a negative. \n
/// Zmień, jeśli obraz jest negatywem.
#define LCD_INVERT_COLORS   false

#elif LCD_DRIVER == LCD_ST7789

// The same settings as above, with values for a typical 240x320 IPS module.
// Te same ustawienia co wyżej, z wartościami dla typowego modułu IPS 240x320.
#define LCD_WIDTH           320
#define LCD_HEIGHT          240
#define LCD_SWAP_XY         true
#define LCD_MIRROR_X        true
#define LCD_MIRROR_Y        false
#define LCD_COLOR_BGR       false
#define LCD_INVERT_COLORS   true

#else
#error "Unknown LCD_DRIVER / Nieznany LCD_DRIVER"
#endif

// ---------- Wi-Fi and web pad / Wi-Fi i strona z wirtualnym padem ----------

/**
 * @brief true = Wi-Fi and the web pad page; false = no Wi-Fi, more free memory. \n
 *        true = Wi-Fi i strona z padem; false = bez Wi-Fi, więcej wolnej pamięci.
 *
 * The monitor prints the page address. The network can also be set up on the page (WIFI tab).
 * Settings saved there take precedence until you change one of the parameters below: then this file
 * applies again.
 *
 * Adres strony wypisuje monitor. Sieć można też ustawić na stronie (zakładka WIFI). Zapisane tam
 * wartości mają pierwszeństwo, dopóki nie zmienisz któregoś z poniższych parametrów: wtedy znów
 * obowiązuje ten plik.
 */
#define WIFI_ENABLED        true

/**
 * @brief Name of your home network, 2.4 GHz only. Empty = the ESP32 creates its own network. \n
 *        Nazwa Twojej sieci domowej, tylko 2,4 GHz. Pusta = ESP32 tworzy własną sieć.
 *
 * The ESP32 also creates its own network when it cannot connect within 15 seconds.
 *
 * Własna sieć powstaje też wtedy, gdy nie uda się połączyć przez 15 sekund.
 */
#define WIFI_SSID           ""

/// @brief Home network password, 8-63 characters. Empty = open network. \n
/// Hasło sieci domowej, 8-63 znaki. Puste = sieć otwarta.
#define WIFI_PASSWORD       ""

/// @brief Device name shown in the router, also the name of the ESP32's own network. \n
/// Nazwa urządzenia widoczna w routerze, a także nazwa własnej sieci ESP32.
#define WIFI_DEVICE_NAME    "Hexen"

/// @brief Password of the ESP32's own network, 8-63 characters. Empty = open network. \n
/// Hasło własnej sieci ESP32, 8-63 znaki. Puste = sieć otwarta.
#define WIFI_OWN_PASSWORD   ""

/// @brief Country code, selects the allowed radio channels (1-13 in Poland). It is not the page
/// language, see WEB_LANGUAGE. \n
/// Kod kraju, decyduje o dozwolonych kanałach radia (w Polsce 1-13). To nie jest język strony, ten
/// ustawia WEB_LANGUAGE.
#define WIFI_COUNTRY        "PL"

/**
 * @brief Language of the web pad and Wi-Fi settings page and of the multiloader menu, without
 *        quotes: PL (Polish), EN (English), ES (Spanish), CS (Czech), FR (French), DE (German),
 *        RU (Russian). \n
 *        Język strony z padem i ustawieniami Wi-Fi oraz menu programu multiloader, bez cudzysłowu:
 *        PL (polski), EN (angielski), ES (hiszpański), CS (czeski), FR (francuski), DE (niemiecki),
 *        RU (rosyjski).
 *
 * Each language is one file in src/lang. PL.h explains how to add another one.
 *
 * Każdy język to jeden plik w src/lang. W PL.h jest opis, jak dodać następny.
 */
#define WEB_LANGUAGE        EN

/**
 * @brief Stick on the web pad: true = analog, a slight tilt turns slowly and a full tilt fast;
 *        false = only directions, every tilt turns at the same speed. \n
 *        Gałka pada na stronie: true = analogowa, lekkie wychylenie obraca powoli, a pełne szybko;
 *        false = same kierunki, każde wychylenie obraca tak samo szybko.
 *
 * The turn speed slider on the page works in both cases.
 *
 * Suwak czułości obrotu na stronie działa w obu przypadkach.
 */
#define WEB_PAD_ANALOG      true

// ---------- Diagnostics / Diagnostyka ----------

/// @brief true = print the memory state every 5 seconds. Internal memory (SRAM) is needed by Wi-Fi
/// and others, PSRAM by the game data. \n
/// true = co 5 sekund wypisuje stan pamięci. Pamięć wewnętrzna (SRAM) jest potrzebna m.in. dla
/// Wi-Fi, a PSRAM dla danych gry.
#define LOG_MEMORY          true

/// @brief true = print the load of both cores and the share of each task every 5 seconds. \n
/// true = co 5 sekund wypisuje obciążenie obu rdzeni i udział poszczególnych zadań.
#define LOG_CPU             true

// ---------- SD card (SPI3, separate bus) / Karta SD (SPI3, osobna magistrala) ----------
#define SD_PIN_SCLK         7       ///< SPI clock. \n
                                    ///< Zegar SPI.
#define SD_PIN_MOSI         38      ///< Data to the card. \n
                                    ///< Dane do karty.
#define SD_PIN_MISO         13      ///< Data from the card. \n
                                    ///< Dane z karty.
#define SD_PIN_CS           3       ///< Card chip select. \n
                                    ///< Wybór karty.

/// @brief SPI clock frequency in kHz. If the card has read errors, lower it, for example to 10000.
/// \n
/// Częstotliwość zegara SPI w kHz. Przy błędach odczytu karty zmniejsz ją, np. do 10000.
#define SD_SPI_KHZ          20000

/// @brief Directory under which the program sees the card. \n
/// Katalog, pod którym program widzi kartę.
#define SD_MOUNT_POINT      "/sdcard"

/// @brief Hexen data file on the card. \n
/// Plik z danymi Hexena na karcie.
#define HEXEN_WAD_PATH      SD_MOUNT_POINT "/hexen.wad"

/// @brief Directory for the saved games and settings of Hexen. \n
/// Katalog na zapisy gry i ustawienia Hexena.
#define HEXEN_SAVE_DIR      SD_MOUNT_POINT "/hexen"

/// @brief Hexen program on the card, used only by the multiloader. \n
/// Program Hexena na karcie, używany tylko przez multiloader.
#define HEXEN_BIN_PATH      SD_MOUNT_POINT "/hexen.bin"

/// @brief Heretic data file on the card. \n
/// Plik z danymi Heretica na karcie.
#define HERETIC_WAD_PATH    SD_MOUNT_POINT "/heretic.wad"

/// @brief Directory for the saved games and settings of Heretic. \n
/// Katalog na zapisy gry i ustawienia Heretica.
#define HERETIC_SAVE_DIR    SD_MOUNT_POINT "/heretic"

/// @brief Heretic program on the card, used only by the multiloader. \n
/// Program Heretica na karcie, używany tylko przez multiloader.
#define HERETIC_BIN_PATH    SD_MOUNT_POINT "/heretic.bin"

/// @brief Doom data file on the card. Keep the original file name, because the game recognizes its
/// version by it. \n
/// Plik z danymi Dooma na karcie. Zostaw oryginalną nazwę pliku, bo gra rozpoznaje po niej swoją
/// wersję.
#define DOOM_WAD_PATH       SD_MOUNT_POINT "/doom.wad"

/// @brief Directory for the saved games and settings of Doom. \n
/// Katalog na zapisy gry i ustawienia Dooma.
#define DOOM_SAVE_DIR       SD_MOUNT_POINT "/doom"

/// @brief Doom program on the card, used only by the multiloader. \n
/// Program Dooma na karcie, używany tylko przez multiloader.
#define DOOM_BIN_PATH       SD_MOUNT_POINT "/doom.bin"

/// @brief Doom II data file on the card. Keep the original file name here too. \n
/// Plik z danymi Dooma II na karcie. Tu też zostaw oryginalną nazwę pliku.
#define DOOM2_WAD_PATH      SD_MOUNT_POINT "/doom2.wad"

/// @brief Directory for the saved games and settings of Doom II. \n
/// Katalog na zapisy gry i ustawienia Dooma II.
#define DOOM2_SAVE_DIR      SD_MOUNT_POINT "/doom2"

/// @brief Doom II program on the card, used only by the multiloader. \n
/// Program Dooma II na karcie, używany tylko przez multiloader.
#define DOOM2_BIN_PATH      SD_MOUNT_POINT "/doom2.bin"

/// @brief TNT: Evilution data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry TNT: Evilution na karcie. Tu też zostaw oryginalną nazwę pliku.
#define TNT_WAD_PATH        SD_MOUNT_POINT "/tnt.wad"

/// @brief Directory for the saved games and settings of TNT: Evilution. \n
/// Katalog na zapisy gry i ustawienia TNT: Evilution.
#define TNT_SAVE_DIR        SD_MOUNT_POINT "/tnt"

/// @brief TNT: Evilution program on the card, used only by the multiloader. \n
/// Program gry TNT: Evilution na karcie, używany tylko przez multiloader.
#define TNT_BIN_PATH        SD_MOUNT_POINT "/tnt.bin"

/// @brief The Plutonia Experiment data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry The Plutonia Experiment na karcie. Tu też zostaw oryginalną nazwę pliku.
#define PLUTONIA_WAD_PATH   SD_MOUNT_POINT "/plutonia.wad"

/// @brief Directory for the saved games and settings of The Plutonia Experiment. \n
/// Katalog na zapisy gry i ustawienia The Plutonia Experiment.
#define PLUTONIA_SAVE_DIR   SD_MOUNT_POINT "/plutonia"

/// @brief The Plutonia Experiment program on the card, used only by the multiloader. \n
/// Program gry The Plutonia Experiment na karcie, używany tylko przez multiloader.
#define PLUTONIA_BIN_PATH   SD_MOUNT_POINT "/plutonia.bin"

/// @brief Freedoom: Phase 1 data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry Freedoom: Phase 1 na karcie. Tu też zostaw oryginalną nazwę pliku.
#define FREEDOOM1_WAD_PATH  SD_MOUNT_POINT "/freedoom1.wad"

/// @brief Directory for the saved games and settings of Freedoom: Phase 1. \n
/// Katalog na zapisy gry i ustawienia Freedoom: Phase 1.
#define FREEDOOM1_SAVE_DIR  SD_MOUNT_POINT "/freedoom1"

/// @brief Freedoom: Phase 1 program on the card, used only by the multiloader. \n
/// Program gry Freedoom: Phase 1 na karcie, używany tylko przez multiloader.
#define FREEDOOM1_BIN_PATH  SD_MOUNT_POINT "/freedoom1.bin"

/// @brief Freedoom: Phase 2 data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry Freedoom: Phase 2 na karcie. Tu też zostaw oryginalną nazwę pliku.
#define FREEDOOM2_WAD_PATH  SD_MOUNT_POINT "/freedoom2.wad"

/// @brief Directory for the saved games and settings of Freedoom: Phase 2. \n
/// Katalog na zapisy gry i ustawienia Freedoom: Phase 2.
#define FREEDOOM2_SAVE_DIR  SD_MOUNT_POINT "/freedoom2"

/// @brief Freedoom: Phase 2 program on the card, used only by the multiloader. \n
/// Program gry Freedoom: Phase 2 na karcie, używany tylko przez multiloader.
#define FREEDOOM2_BIN_PATH  SD_MOUNT_POINT "/freedoom2.bin"

// ---------- MAX98357 sound (I2S) / Dźwięk MAX98357 (I2S) ----------
#define I2S_PIN_BCLK        5       ///< Bit clock (BCLK). \n
                                    ///< Zegar bitów (BCLK).
#define I2S_PIN_LRC         6       ///< Left/right channel clock (LRC). \n
                                    ///< Zegar kanałów lewy/prawy (LRC).
#define I2S_PIN_DIN         4       ///< Audio data to the amplifier (DIN). \n
                                    ///< Dane dźwięku do wzmacniacza (DIN).

/// @brief Overall volume, 0-100. \n
/// Ogólna głośność, 0-100.
#define SOUND_VOLUME        60

/// @brief true = music and sound effects; false = effects only, more free memory and CPU time.
/// Music comes from an emulated AdLib card, computed on core 1. \n
/// true = muzyka i efekty; false = same efekty, więcej wolnej pamięci i czasu procesora. Muzykę
/// daje emulowana karta AdLib, liczona na rdzeniu 1.
#define MUSIC_ENABLED       true

// ---------- Buttons / Przyciski ----------

/// @brief true = buttons connected to the pins below; false = no buttons, these pins stay free. \n
/// true = przyciski podłączone do poniższych pinów; false = bez przycisków, te piny zostają wolne.
#define BUTTONS_ENABLED     true

// Each button connects its GPIO to GND, no resistors are needed. -1 = no such button.
// Każdy przycisk łączy GPIO z GND, rezystory nie są potrzebne. -1 = nie ma przycisku.
#define BTN_PIN_UP          1       ///< Forward; in the menu: up. \n
                                    ///< Naprzód, w menu: w górę.
#define BTN_PIN_DOWN        2       ///< Backward; in the menu: down. \n
                                    ///< Do tyłu, w menu: w dół.
#define BTN_PIN_LEFT        42      ///< Turn left. \n
                                    ///< Obrót w lewo.
#define BTN_PIN_RIGHT       41      ///< Turn right. \n
                                    ///< Obrót w prawo.
#define BTN_PIN_FIRE        40      ///< Fire; in the menu: select. \n
                                    ///< Strzał, w menu: wybór.
#define BTN_PIN_USE         39      ///< Open doors; in the menu: back. \n
                                    ///< Otwieranie drzwi, w menu: cofnij.
#define BTN_PIN_JUMP        47      ///< Jump. In Heretic: fly up, together with STRAFE: fly down. \n
                                    ///< Skok. W Hereticu: lot w górę, razem ze STRAFE: w dół.
#define BTN_PIN_STRAFE      8       ///< While held, left/right step sideways. \n
                                    ///< Trzymany: lewo/prawo to krok w bok.
#define BTN_PIN_WEAPON      18      ///< Next weapon. \n
                                    ///< Następna broń.
#define BTN_PIN_INV_NEXT    17      ///< Next inventory item. In Doom: previous weapon. \n
                                    ///< Następny przedmiot. W Doomie: poprzednia broń.
#define BTN_PIN_INV_USE     16      ///< Use the selected item. \n
                                    ///< Użycie wybranego przedmiotu.
#define BTN_PIN_MENU        15      ///< Menu; together with STRAFE: map. \n
                                    ///< Menu, razem ze STRAFE: mapa.
