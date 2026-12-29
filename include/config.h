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

// ---------- Board / Płytka ----------

// Board models for BOARD. / Modele płytek dla BOARD.
#define ESP32S3N16R8                1   ///< ESP32-S3 N16R8 with separate modules. \n
                                        ///< ESP32-S3 N16R8 z osobnymi modułami.
#define ESP32S3_TOUCH_LCD_1_54      2   ///< Waveshare ESP32-S3-Touch-LCD-1.54.

/// @brief Board model: ESP32S3N16R8 or ESP32S3_TOUCH_LCD_1_54. After changing it, build all games and
/// the multiloader again. \n
/// Model płytki: ESP32S3N16R8 albo ESP32S3_TOUCH_LCD_1_54. Po zmianie skompiluj od nowa wszystkie
/// gry i multiloader.
#define BOARD                       ESP32S3N16R8

// ---------- Display (SPI2) / Ekran (SPI2) ----------

// Display types for LCD_DRIVER. / Typy ekranu dla LCD_DRIVER.
#define LCD_ILI9341         1       ///< ILI9341, 320x240.
#define LCD_ST7789          2       ///< ST7789, 320x240 or other, for example 240x240. \n
                                    ///< ST7789, 320x240 albo inny, np. 240x240.

// Picture rotation for LCD_ROTATION, clockwise. / Obrót obrazu dla LCD_ROTATION, w prawo.
#define LCD_ROTATE_0        0       ///< Normal position. \n
                                    ///< Normalne położenie.
#define LCD_ROTATE_90       90      ///< Quarter turn right. \n
                                    ///< Ćwierć obrotu w prawo.
#define LCD_ROTATE_180      180     ///< Upside down. \n
                                    ///< Do góry nogami.
#define LCD_ROTATE_270      270     ///< Quarter turn left. \n
                                    ///< Ćwierć obrotu w lewo.

#if BOARD == ESP32S3N16R8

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

/**
 * @brief Picture rotation: LCD_ROTATE_0, LCD_ROTATE_90, LCD_ROTATE_180 or LCD_ROTATE_270. \n
 *        Obrót obrazu: LCD_ROTATE_0, LCD_ROTATE_90, LCD_ROTATE_180 albo LCD_ROTATE_270.
 *
 * On a 320x240 display LCD_ROTATE_90 and LCD_ROTATE_270 give a vertical screen, 240 pixels wide. They need
 * LCD_SCALING 1 and a narrower picture, for example 240x180.
 *
 * Na ekranie 320x240 LCD_ROTATE_90 i LCD_ROTATE_270 dają ekran pionowy o szerokości 240 pikseli. Wymagają
 * LCD_SCALING 1 i węższego obrazu, np. 240x180.
 */
#define LCD_ROTATION        LCD_ROTATE_180

/**
 * @brief 1 = the picture is scaled to LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT; 0 = no scaling. \n
 *        1 = obraz jest skalowany do LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT; 0 = bez skalowania.
 *
 * With 0 the scaling code is not compiled at all. Set 0 for a 320x240 display and 1 for any other size.
 *
 * Przy 0 kod skalowania w ogóle nie jest kompilowany. Ustaw 0 dla ekranu 320x240, a 1 dla każdego innego
 * rozmiaru.
 */
#define LCD_SCALING         0

/// @brief Width of the picture on the display, in pixels. Used only when LCD_SCALING is 1. The picture
/// is in the middle of the display. The original proportions are 4:3. \n
/// Szerokość obrazu na ekranie, w pikselach. Działa tylko, gdy LCD_SCALING ma wartość 1. Obraz jest na
/// środku ekranu. Oryginalne proporcje to 4:3.
#define LCD_PICTURE_WIDTH   320

/// @brief Height of the picture on the display, in pixels. \n
/// Wysokość obrazu na ekranie, w pikselach.
#define LCD_PICTURE_HEIGHT  240

/// @brief Offset of the picture in the memory of the display, left to right, in pixels. Needed by some
/// small modules, for example 240x280. Give the value for LCD_ROTATE_0, the program converts it for the
/// other rotations. Used only when LCD_SCALING is 1. \n
/// Przesunięcie obrazu w pamięci ekranu w poziomie, w pikselach. Potrzebują go niektóre małe
/// moduły, np. 240x280. Podaj wartość dla LCD_ROTATE_0, program przelicza ją dla innych obrotów. Działa
/// tylko, gdy LCD_SCALING ma wartość 1.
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

/// @brief Display height in pixels, in landscape. A size other than 320x240 needs LCD_SCALING 1. \n
/// Wysokość ekranu w pikselach, w poziomie. Rozmiar inny niż 320x240 wymaga LCD_SCALING 1.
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

#elif BOARD == ESP32S3_TOUCH_LCD_1_54

// Built-in ST7789 IPS display, 240x240. The settings mean the same as above. The pins are fixed on the
// board, so do not change them.
// Wbudowany ekran IPS ST7789, 240x240. Ustawienia znaczą to samo co wyżej. Piny są stałe na płytce,
// więc ich nie zmieniaj.
#define LCD_DRIVER          LCD_ST7789
#define LCD_PIN_SCLK        38
#define LCD_PIN_MOSI        39
#define LCD_PIN_CS          21
#define LCD_PIN_DC          45
#define LCD_PIN_RST         40
#define LCD_PIN_BL          46
#define LCD_BL_ON_LEVEL     1
#define LCD_SPI_HZ          (40 * 1000 * 1000)
#define LCD_ROTATION        LCD_ROTATE_90
#define LCD_SCALING         1
#define LCD_PICTURE_WIDTH   240
#define LCD_PICTURE_HEIGHT  180
#define LCD_GAP_X           0
#define LCD_GAP_Y           0
#define LCD_WIDTH           240
#define LCD_HEIGHT          240
#define LCD_SWAP_XY         false
#define LCD_MIRROR_X        false
#define LCD_MIRROR_Y        false
#define LCD_COLOR_BGR       false
#define LCD_INVERT_COLORS   true

#else
#error "Unknown BOARD / Nieznana BOARD"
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

/// @brief Device name shown in the router, 1-32 characters. Characters other than letters a-z and A-Z and
/// digits are replaced with hyphens. \n
/// Nazwa urządzenia widoczna w routerze, 1-32 znaki. Znaki inne niż litery a-z i A-Z oraz cyfry są
/// zamieniane na myślniki.
#define WIFI_DEVICE_NAME    "HellBox"

/// @brief Name (SSID) of the ESP32's own network, 1-32 characters. \n
/// Nazwa (SSID) własnej sieci ESP32, 1-32 znaki.
#define WIFI_OWN_SSID       "HellBox"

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

/**
 * @brief true = the multiloader starts with a card with a QR code of the web pad address, the game cards
 *        are next to it (left/right); false = it starts with the games. \n
 *        true = multiloader zaczyna od karty z kodem QR adresu strony z padem, a karty z grami są obok
 *        (lewo/prawo); false = zaczyna od gier.
 *
 * The phone must be in the network whose name is above the code. The size of the code follows the display
 * settings. The card needs WIFI_ENABLED true. Only the multiloader uses this setting.
 *
 * Telefon musi być w sieci, której nazwa jest nad kodem. Rozmiar kodu wynika z ustawień ekranu. Karta
 * wymaga WIFI_ENABLED true. Tego ustawienia używa tylko multiloader.
 */
#define MULTILOADER_QR_CARD true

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
#if BOARD == ESP32S3_TOUCH_LCD_1_54
// Built-in microSD slot. The pins are fixed on the board, so do not change them.
// Wbudowane gniazdo microSD. Piny są stałe na płytce, więc ich nie zmieniaj.
#define SD_PIN_SCLK         16
#define SD_PIN_MOSI         15      // SD_CMD
#define SD_PIN_MISO         17      // SD_D0
#define SD_PIN_CS           14      // SD_D3
#else
#define SD_PIN_SCLK         7       ///< SPI clock. \n
                                    ///< Zegar SPI.
#define SD_PIN_MOSI         38      ///< Data to the card. \n
                                    ///< Dane do karty.
#define SD_PIN_MISO         13      ///< Data from the card. \n
                                    ///< Dane z karty.
#define SD_PIN_CS           3       ///< Card chip select. \n
                                    ///< Wybór karty.
#endif

/// @brief SPI clock frequency in kHz. If the card has read errors, lower it, for example to 10000.
/// \n
/// Częstotliwość zegara SPI w kHz. Przy błędach odczytu karty zmniejsz ją, np. do 10000.
#define SD_SPI_KHZ          20000

/// @brief Directory under which the program sees the card. \n
/// Katalog, pod którym program widzi kartę.
#define SD_MOUNT_POINT      "/sdcard"

/// @brief Directory on the card with all files of the program: programs in bin, WAD files in wad,
/// saved games and settings in save. 1-32 characters: letters a-z and A-Z, digits, _ and -. After a
/// change build all games and the multiloader again and rename the directory on the card. \n
/// Katalog na karcie ze wszystkimi plikami programu: programy w bin, pliki WAD w wad, zapisy gry
/// i ustawienia w save. 1-32 znaki: litery a-z i A-Z, cyfry, _ i -. Po zmianie skompiluj od nowa
/// wszystkie gry i multiloader i zmień nazwę katalogu na karcie.
#define MAIN_DIR            "HellBox"

/// @brief Directory with the game programs, used only by the multiloader. \n
/// Katalog z programami gier, używany tylko przez multiloader.
#define SD_BIN_DIR          SD_MOUNT_POINT "/" MAIN_DIR "/bin"

/// @brief Directory with the WAD files. \n
/// Katalog z plikami WAD.
#define SD_WAD_DIR          SD_MOUNT_POINT "/" MAIN_DIR "/wad"

/// @brief Directory with the saved games and settings, a separate one inside for each game. \n
/// Katalog z zapisami gry i ustawieniami, w nim osobny dla każdej gry.
#define SD_SAVE_DIR         SD_MOUNT_POINT "/" MAIN_DIR "/save"

/// @brief Hexen data file on the card. \n
/// Plik z danymi Hexena na karcie.
#define HEXEN_WAD_PATH      SD_WAD_DIR "/hexen.wad"

/// @brief Directory for the saved games and settings of Hexen. \n
/// Katalog na zapisy gry i ustawienia Hexena.
#define HEXEN_SAVE_DIR      SD_SAVE_DIR "/hexen"

/// @brief Hexen program on the card, used only by the multiloader. \n
/// Program Hexena na karcie, używany tylko przez multiloader.
#define HEXEN_BIN_PATH      SD_BIN_DIR "/hexen.bin"

/// @brief Heretic data file on the card. \n
/// Plik z danymi Heretica na karcie.
#define HERETIC_WAD_PATH    SD_WAD_DIR "/heretic.wad"

/// @brief Directory for the saved games and settings of Heretic. \n
/// Katalog na zapisy gry i ustawienia Heretica.
#define HERETIC_SAVE_DIR    SD_SAVE_DIR "/heretic"

/// @brief Heretic program on the card, used only by the multiloader. \n
/// Program Heretica na karcie, używany tylko przez multiloader.
#define HERETIC_BIN_PATH    SD_BIN_DIR "/heretic.bin"

/// @brief Doom data file on the card. Keep the original file name, because the game recognizes its
/// version by it. \n
/// Plik z danymi Dooma na karcie. Zostaw oryginalną nazwę pliku, bo gra rozpoznaje po niej swoją
/// wersję.
#define DOOM_WAD_PATH       SD_WAD_DIR "/doom.wad"

/// @brief Directory for the saved games and settings of Doom. \n
/// Katalog na zapisy gry i ustawienia Dooma.
#define DOOM_SAVE_DIR       SD_SAVE_DIR "/doom"

/// @brief Doom program on the card, used only by the multiloader. \n
/// Program Dooma na karcie, używany tylko przez multiloader.
#define DOOM_BIN_PATH       SD_BIN_DIR "/doom.bin"

/// @brief Doom II data file on the card. Keep the original file name here too. \n
/// Plik z danymi Dooma II na karcie. Tu też zostaw oryginalną nazwę pliku.
#define DOOM2_WAD_PATH      SD_WAD_DIR "/doom2.wad"

/// @brief Directory for the saved games and settings of Doom II. \n
/// Katalog na zapisy gry i ustawienia Dooma II.
#define DOOM2_SAVE_DIR      SD_SAVE_DIR "/doom2"

/// @brief Doom II program on the card, used only by the multiloader. \n
/// Program Dooma II na karcie, używany tylko przez multiloader.
#define DOOM2_BIN_PATH      SD_BIN_DIR "/doom2.bin"

/// @brief TNT: Evilution data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry TNT: Evilution na karcie. Tu też zostaw oryginalną nazwę pliku.
#define TNT_WAD_PATH        SD_WAD_DIR "/tnt.wad"

/// @brief Directory for the saved games and settings of TNT: Evilution. \n
/// Katalog na zapisy gry i ustawienia TNT: Evilution.
#define TNT_SAVE_DIR        SD_SAVE_DIR "/tnt"

/// @brief TNT: Evilution program on the card, used only by the multiloader. \n
/// Program gry TNT: Evilution na karcie, używany tylko przez multiloader.
#define TNT_BIN_PATH        SD_BIN_DIR "/tnt.bin"

/// @brief The Plutonia Experiment data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry The Plutonia Experiment na karcie. Tu też zostaw oryginalną nazwę pliku.
#define PLUTONIA_WAD_PATH   SD_WAD_DIR "/plutonia.wad"

/// @brief Directory for the saved games and settings of The Plutonia Experiment. \n
/// Katalog na zapisy gry i ustawienia The Plutonia Experiment.
#define PLUTONIA_SAVE_DIR   SD_SAVE_DIR "/plutonia"

/// @brief The Plutonia Experiment program on the card, used only by the multiloader. \n
/// Program gry The Plutonia Experiment na karcie, używany tylko przez multiloader.
#define PLUTONIA_BIN_PATH   SD_BIN_DIR "/plutonia.bin"

/// @brief Freedoom: Phase 1 data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry Freedoom: Phase 1 na karcie. Tu też zostaw oryginalną nazwę pliku.
#define FREEDOOM1_WAD_PATH  SD_WAD_DIR "/freedoom1.wad"

/// @brief Directory for the saved games and settings of Freedoom: Phase 1. \n
/// Katalog na zapisy gry i ustawienia Freedoom: Phase 1.
#define FREEDOOM1_SAVE_DIR  SD_SAVE_DIR "/freedoom1"

/// @brief Freedoom: Phase 1 program on the card, used only by the multiloader. \n
/// Program gry Freedoom: Phase 1 na karcie, używany tylko przez multiloader.
#define FREEDOOM1_BIN_PATH  SD_BIN_DIR "/freedoom1.bin"

/// @brief Freedoom: Phase 2 data file on the card. Keep the original file name here too. \n
/// Plik z danymi gry Freedoom: Phase 2 na karcie. Tu też zostaw oryginalną nazwę pliku.
#define FREEDOOM2_WAD_PATH  SD_WAD_DIR "/freedoom2.wad"

/// @brief Directory for the saved games and settings of Freedoom: Phase 2. \n
/// Katalog na zapisy gry i ustawienia Freedoom: Phase 2.
#define FREEDOOM2_SAVE_DIR  SD_SAVE_DIR "/freedoom2"

/// @brief Freedoom: Phase 2 program on the card, used only by the multiloader. \n
/// Program gry Freedoom: Phase 2 na karcie, używany tylko przez multiloader.
#define FREEDOOM2_BIN_PATH  SD_BIN_DIR "/freedoom2.bin"

/// @brief Hacx data file on the card, version 1.2. Keep the original file name here too. \n
/// Plik z danymi gry Hacx na karcie, wersja 1.2. Tu też zostaw oryginalną nazwę pliku.
#define HACX_WAD_PATH       SD_WAD_DIR "/hacx.wad"

/// @brief Directory for the saved games and settings of Hacx. \n
/// Katalog na zapisy gry i ustawienia Hacx.
#define HACX_SAVE_DIR       SD_SAVE_DIR "/hacx"

/// @brief Hacx program on the card, used only by the multiloader. \n
/// Program gry Hacx na karcie, używany tylko przez multiloader.
#define HACX_BIN_PATH       SD_BIN_DIR "/hacx.bin"

/// @brief Strife data file on the card. Keep the original file name here too. The recorded voices are in
/// a second file, voices.wad, in the same directory. The game also works without it. \n
/// Plik z danymi gry Strife na karcie. Tu też zostaw oryginalną nazwę pliku. Nagrane głosy są w drugim
/// pliku, voices.wad, w tym samym katalogu. Gra działa też bez niego.
#define STRIFE_WAD_PATH     SD_WAD_DIR "/strife1.wad"

/// @brief Directory for the saved games and settings of Strife. \n
/// Katalog na zapisy gry i ustawienia Strife.
#define STRIFE_SAVE_DIR     SD_SAVE_DIR "/strife"

/// @brief Strife program on the card, used only by the multiloader. \n
/// Program gry Strife na karcie, używany tylko przez multiloader.
#define STRIFE_BIN_PATH     SD_BIN_DIR "/strife.bin"

// ---------- Sound (I2S) / Dźwięk (I2S) ----------

// Sound chips for SOUND_DRIVER. / Układy dźwięku dla SOUND_DRIVER.
#define SOUND_MAX98357      1       ///< MAX98357 amplifier, no configuration. \n
                                    ///< Wzmacniacz MAX98357, bez konfiguracji.
#define SOUND_ES8311        2       ///< ES8311 codec, configured through I2C. \n
                                    ///< Kodek ES8311, konfigurowany przez I2C.

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// Built-in ES8311 codec with an amplifier. The pins are fixed on the board, so do not change them.
// Wbudowany kodek ES8311 ze wzmacniaczem. Piny są stałe na płytce, więc ich nie zmieniaj.
#define SOUND_DRIVER        SOUND_ES8311
#define I2S_PIN_MCLK        8       // zegar kodeka
#define I2S_PIN_BCLK        9
#define I2S_PIN_LRC         10
#define I2S_PIN_DIN         12
#define I2C_PIN_SDA         42
#define I2C_PIN_SCL         41
#define SOUND_PIN_AMP       7       // wlacznik wzmacniacza
#else
/// @brief Sound chip. \n
/// Układ dźwięku.
#define SOUND_DRIVER        SOUND_MAX98357
#define I2S_PIN_BCLK        5       ///< Bit clock (BCLK). \n
                                    ///< Zegar bitów (BCLK).
#define I2S_PIN_LRC         6       ///< Left/right channel clock (LRC). \n
                                    ///< Zegar kanałów lewy/prawy (LRC).
#define I2S_PIN_DIN         4       ///< Audio data to the amplifier (DIN). \n
                                    ///< Dane dźwięku do wzmacniacza (DIN).
#endif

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

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// Built-in buttons: BOOT = GPIO 0, PLUS = GPIO 4, PWR = GPIO 5. Use only these numbers or -1, because the
// other pins are used by the display, card and sound. BOOT held during startup starts the upload mode.
// Wbudowane przyciski: BOOT = GPIO 0, PLUS = GPIO 4, PWR = GPIO 5. Używaj tylko tych numerów albo -1, bo
// inne piny zajmują ekran, karta i dźwięk. BOOT trzymany przy starcie włącza tryb wgrywania programu.
#define BTN_PIN_UP          -1
#define BTN_PIN_DOWN        -1
#define BTN_PIN_LEFT        0       // BOOT
#define BTN_PIN_RIGHT       -1
#define BTN_PIN_FIRE        4       // PLUS
#define BTN_PIN_USE         -1
#define BTN_PIN_JUMP        -1
#define BTN_PIN_STRAFE      -1
#define BTN_PIN_WEAPON      -1
#define BTN_PIN_INV_NEXT    -1
#define BTN_PIN_INV_USE     -1
#define BTN_PIN_MENU        5       // PWR
#else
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
                                    ///< In Strife together with STRAFE: current mission. \n
                                    ///< Skok. W Hereticu: lot w górę, razem ze STRAFE: w dół. \n
                                    ///< W Strife razem ze STRAFE: bieżąca misja.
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
#endif
