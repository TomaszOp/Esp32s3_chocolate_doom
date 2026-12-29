/**
 * @file
 * @brief Multiloader: menu that runs the games from the SD card. \n
 *        Multiloader: menu, które uruchamia gry z karty SD.
 *
 * The menu shows the title picture of one game at a time, only of those whose WAD files are on the
 * card. RIGHT and DOWN go to the next game, LEFT and UP to the previous one. FIRE copies the program of
 * the game to flash (slot.c) and restarts the device with it.
 *
 * Menu pokazuje obraz tytułowy jednej gry naraz, tylko z tych, których pliki WAD są na karcie. PRAWO i
 * DÓŁ to następna gra, a LEWO i GÓRA poprzednia. STRZAŁ kopiuje program gry do flash (slot.c) i uruchamia
 * z nim urządzenie ponownie.
 *
 * With MULTILOADER_QR_CARD the first card is a QR code with the address of the web pad (qrcard.c). It is
 * between the last and the first game.
 *
 * Z MULTILOADER_QR_CARD pierwszą kartą jest kod QR z adresem strony z padem (qrcard.c). Jest ona między
 * ostatnią a pierwszą grą.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "buttons.h"
#include "config.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "game_port.h"
#include "language.h"
#include "lcd.h"
#include "nvs_flash.h"
#include "qrcard.h"
#include "sdcard.h"
#include "slot.h"
#include "text.h"
#include "title.h"
#include "wad.h"
#include "webpad.h"
#include "wifi.h"

/// @brief Number of games known to the menu. \n
/// Liczba gier znanych menu.
#define NUM_GAMES       10

/// @brief Top edge of the first text line under the picture. \n
/// Górna krawędź pierwszej linii tekstu pod obrazem.
#define LINE1_Y         203

/// @brief Top edge of the second text line under the picture. \n
/// Górna krawędź drugiej linii tekstu pod obrazem.
#define LINE2_Y         221

/// @brief Width of the progress bar. \n
/// Szerokość paska postępu.
#define BAR_WIDTH       224

/// @brief Brightness of a game that cannot be run, in percent. \n
/// Jasność gry, której nie można uruchomić, w procentach.
#define DIMMED          40

/// @brief Color of the game name and the progress bar. \n
/// Kolor nazwy gry i paska postępu.
#define COLOR_SELECTED  0xFFC83C

/// @brief Color of other texts. \n
/// Kolor pozostałych napisów.
#define COLOR_TEXT      0xA0A0A0

/// @brief Color of error messages. \n
/// Kolor komunikatów o błędach.
#define COLOR_ERROR     0xFF7850

/// @brief Buttons used by the menu. \n
/// Przyciski używane przez menu.
#define MASK(button)    (1u << PORT_BTN_##button)

/// @brief Buttons that go to the next card. \n
/// Przyciski, które przechodzą do następnej karty.
#define MASK_NEXT       (MASK(RIGHT) | MASK(DOWN))

/// @brief Buttons that go to the previous card. \n
/// Przyciski, które przechodzą do poprzedniej karty.
#define MASK_PREVIOUS   (MASK(LEFT) | MASK(UP))

/// @brief How often the card with the QR code checks the network, in milliseconds. \n
/// Co ile milisekund karta z kodem QR sprawdza sieć.
#define NETWORK_CHECK_MS 500

/// @brief Group of settings in NVS with the game run last. \n
/// Grupa ustawień w NVS z ostatnio uruchomioną grą.
#define NVS_GROUP       "menu"

/// @brief Name of the setting with the game run last. \n
/// Nazwa ustawienia z ostatnio uruchomioną grą.
#define NVS_LAST_GAME   "last"

/// @brief Name and files of a game. \n
/// Nazwa i pliki gry.
typedef struct {
    /// @brief Name shown under the picture. \n
    /// Nazwa pod obrazem.
    const char *name;
    /// @brief Program file on the card. \n
    /// Plik programu na karcie.
    const char *bin_path;
    /// @brief Data file on the card. \n
    /// Plik z danymi na karcie.
    const char *wad_path;
} game_info_t;

/// @brief Game in the menu. \n
/// Gra w menu.
typedef struct {
    /// @brief Name and files of the game. \n
    /// Nazwa i pliki gry.
    const game_info_t *info;
    /// @brief true when the program file is on the card. \n
    /// true, gdy plik programu jest na karcie.
    bool has_program;
    /// @brief Title picture, NULL when it could not be read. \n
    /// Obraz tytułowy, NULL, gdy nie udało się go wczytać.
    uint8_t *title;
    /// @brief Palette of the title picture. \n
    /// Paleta obrazu tytułowego.
    uint8_t palette[TITLE_PALETTE_SIZE];
} item_t;

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "menu";

/// @brief All known games in the order in which they are shown. New game: add it here, increase
/// NUM_GAMES and add its files to include/config.h. \n
/// Wszystkie znane gry w kolejności, w jakiej są pokazywane. Nowa gra: dopisz ją tutaj, zwiększ
/// NUM_GAMES i dodaj jej pliki w include/config.h.
static const game_info_t games[NUM_GAMES] = {
    { "Hexen", HEXEN_BIN_PATH, HEXEN_WAD_PATH },
    { "Heretic", HERETIC_BIN_PATH, HERETIC_WAD_PATH },
    { "Doom", DOOM_BIN_PATH, DOOM_WAD_PATH },
    { "Doom II", DOOM2_BIN_PATH, DOOM2_WAD_PATH },
    { "TNT: Evilution", TNT_BIN_PATH, TNT_WAD_PATH },
    { "The Plutonia Experiment", PLUTONIA_BIN_PATH, PLUTONIA_WAD_PATH },
    { "Freedoom: Phase 1", FREEDOOM1_BIN_PATH, FREEDOOM1_WAD_PATH },
    { "Freedoom: Phase 2", FREEDOOM2_BIN_PATH, FREEDOOM2_WAD_PATH },
    { "Hacx", HACX_BIN_PATH, HACX_WAD_PATH },
    { "Strife", STRIFE_BIN_PATH, STRIFE_WAD_PATH },
};

/// @brief Games found on the card. \n
/// Gry znalezione na karcie.
static item_t items[NUM_GAMES];

/// @brief Number of games found on the card. \n
/// Liczba gier znalezionych na karcie.
static int num_items;

/// @brief Picture being drawn, SCREEN_WIDTH x SCREEN_HEIGHT (PSRAM). \n
/// Rysowany obraz, SCREEN_WIDTH x SCREEN_HEIGHT (PSRAM).
static uint16_t *canvas;

/// @brief Position of the selected game in items. \n
/// Położenie wybranej gry w items.
static int selected;

/// @brief true = selected is the game run last and has not been shown yet. \n
/// true = selected to ostatnio uruchomiona gra, jeszcze nie pokazana.
static bool last_game_found;

/// @brief true = the card with the QR code is in use. \n
/// true = karta z kodem QR jest używana.
static bool qr_card;

/**
 * @brief Fills a rectangle with one color. \n
 *        Wypełnia prostokąt jednym kolorem.
 *
 * @param[in] x      Left edge. \n
 *                   Lewa krawędź.
 * @param[in] y      Top edge. \n
 *                   Górna krawędź.
 * @param[in] width  Width in pixels. \n
 *                   Szerokość w pikselach.
 * @param[in] height Height in pixels. \n
 *                   Wysokość w pikselach.
 * @param[in] rgb    Color, 0xRRGGBB. \n
 *                   Kolor, 0xRRGGBB.
 */
static void fill(int x, int y, int width, int height, uint32_t rgb)
{
    uint16_t color = lcd_color(rgb >> 16, rgb >> 8, rgb);

    for (int row = y; row < y + height; row++) {
        for (int col = x; col < x + width; col++) {
            canvas[row * SCREEN_WIDTH + col] = color;
        }
    }
}

/**
 * @brief Clears the display and draws the title picture of the selected game at the top. \n
 *        Czyści ekran i rysuje na górze obraz tytułowy wybranej gry.
 *
 * @param[in] brightness Brightness in percent. \n
 *                       Jasność w procentach.
 */
static void draw_title(int brightness)
{
    const item_t *item = &items[selected];
    uint16_t colors[256];

    memset(canvas, 0, SCREEN_WIDTH * SCREEN_HEIGHT * sizeof(*canvas));
    if (!item->title) {
        return;
    }
    for (int i = 0; i < 256; i++) {
        const uint8_t *rgb = item->palette + 3 * i;
        colors[i] = lcd_color(rgb[0] * brightness / 100, rgb[1] * brightness / 100, rgb[2] * brightness / 100);
    }
    for (int i = 0; i < GAME_WIDTH * GAME_HEIGHT; i++) {
        canvas[i] = colors[item->title[i]];
    }
}

/**
 * @brief Draws a line of text from the language file. \n
 *        Rysuje linię tekstu z pliku języka.
 *
 * @param[in] center_x Middle of the text. \n
 *                     Środek napisu.
 * @param[in] y        Top edge. \n
 *                     Górna krawędź.
 * @param[in] key      Key from the language file. \n
 *                     Klucz z pliku języka.
 * @param[in] rgb      Color, 0xRRGGBB. \n
 *                     Kolor, 0xRRGGBB.
 */
static void draw_message(int center_x, int y, const char *key, uint32_t rgb)
{
    char text[80];

    language_text(key, text, sizeof(text));
    text_draw(canvas, SCREEN_WIDTH, SCREEN_HEIGHT, center_x, y, text, rgb);
}

/**
 * @brief Draws an arrow next to the game name. \n
 *        Rysuje strzałkę obok nazwy gry.
 *
 * @param[in] x         Tip of the arrow. \n
 *                      Czubek strzałki.
 * @param[in] direction 1 = the arrow points left, -1 = right. \n
 *                      1 = strzałka w lewo, -1 = w prawo.
 */
static void draw_arrow(int x, int direction)
{
    for (int i = 0; i < 10; i++) {
        fill(x + i * direction, 219 - i, 1, 2 * i + 1, COLOR_TEXT);
    }
}

/**
 * @brief Shows the menu: the selected game, its name and its number. \n
 *        Pokazuje menu: wybraną grę, jej nazwę i numer.
 */
static void show_menu(void)
{
    const item_t *item = &items[selected];

    draw_title(item->has_program ? 100 : DIMMED);
    text_draw(canvas, SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH / 2, LINE1_Y, item->info->name, COLOR_SELECTED);
    if (item->has_program) {
        char number[16];
        snprintf(number, sizeof(number), "%d / %d", selected + 1, num_items);
        text_draw(canvas, SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH / 2, LINE2_Y, number, COLOR_TEXT);
    } else {
        draw_message(SCREEN_WIDTH / 2, LINE2_Y, "menuNoFiles", COLOR_ERROR);
    }
    if (num_items > 1 || qr_card) {
        draw_arrow(12, 1);
        draw_arrow(SCREEN_WIDTH - 13, -1);
    }
    lcd_show_lines(canvas, 0, SCREEN_HEIGHT);
}

/**
 * @brief Shows the selected game with a message under it. \n
 *        Pokazuje wybraną grę z komunikatem pod nią.
 *
 * @param[in] key Key from the language file. \n
 *                Klucz z pliku języka.
 * @param[in] rgb Color of the message, 0xRRGGBB. \n
 *                Kolor komunikatu, 0xRRGGBB.
 */
static void show_game(const char *key, uint32_t rgb)
{
    draw_title(100);
    text_draw(canvas, SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH / 2, LINE1_Y, items[selected].info->name, COLOR_SELECTED);
    draw_message(SCREEN_WIDTH / 2, LINE2_Y, key, rgb);
    lcd_show_lines(canvas, 0, SCREEN_HEIGHT);
}

/**
 * @brief Shows the progress of copying the program. \n
 *        Pokazuje postęp kopiowania programu.
 *
 * @param[in] percent Progress, 0-100. \n
 *                    Postęp, 0-100.
 */
static void show_progress(int percent)
{
    static int last = -1;

    if (percent == last) {
        return;
    }
    if (percent < last || last < 0) {
        draw_title(100);
        draw_message(SCREEN_WIDTH / 2, LINE1_Y, "menuCopying", COLOR_TEXT);
        lcd_show_lines(canvas, 0, SCREEN_HEIGHT);
    }
    last = percent;
    const int x = (SCREEN_WIDTH - BAR_WIDTH) / 2;
    fill(x, 223, BAR_WIDTH, 12, COLOR_TEXT);
    fill(x + 1, 224, BAR_WIDTH - 2, 10, 0);
    fill(x + 2, 225, (BAR_WIDTH - 4) * percent / 100, 8, COLOR_SELECTED);
    lcd_show_lines(canvas, 220, 20);
}

/**
 * @brief Reads the name of the game run last. \n
 *        Odczytuje nazwę ostatnio uruchomionej gry.
 *
 * @param[out] name Place for the name, an empty text when there is none. \n
 *                  Miejsce na nazwę, pusty napis, gdy jej nie ma.
 * @param[in] size  Size of the place in bytes. \n
 *                  Rozmiar miejsca w bajtach.
 */
static void load_last_game(char *name, size_t size)
{
    nvs_handle_t nvs;

    name[0] = 0;
    if (nvs_open(NVS_GROUP, NVS_READONLY, &nvs) == ESP_OK) {
        if (nvs_get_str(nvs, NVS_LAST_GAME, name, &size) != ESP_OK) {
            name[0] = 0;
        }
        nvs_close(nvs);
    }
}

/**
 * @brief Saves the name of the game that is being started. \n
 *        Zapisuje nazwę uruchamianej gry.
 *
 * @param[in] name Name of the game. \n
 *                 Nazwa gry.
 */
static void save_last_game(const char *name)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(NVS_GROUP, NVS_READWRITE, &nvs);

    if (err == ESP_OK) {
        err = nvs_set_str(nvs, NVS_LAST_GAME, name);
        if (err == ESP_OK) {
            err = nvs_commit(nvs);
        }
        nvs_close(nvs);
    }
    if (err != ESP_OK) {
        // Gra i tak sie uruchomi, tylko menu jej nie zapamieta.
        ESP_LOGW(TAG, "Last game not saved: %s", esp_err_to_name(err));
    }
}

/**
 * @brief Finds the games on the card, reads their title pictures and selects the one run last. \n
 *        Szuka gier na karcie, wczytuje ich obrazy tytułowe i zaznacza ostatnio uruchomioną.
 */
static void find_games(void)
{
    char last[32];
    struct stat st;
    wad_t wad;

    load_last_game(last, sizeof(last));
    for (int i = 0; i < NUM_GAMES; i++) {
        const game_info_t *info = &games[i];
        item_t *item = &items[num_items];

        if (stat(info->wad_path, &st) != 0 || wad_open(&wad, info->wad_path) != ESP_OK) {
            ESP_LOGI(TAG, "%s: no correct file %s", info->name, info->wad_path);
            continue;
        }
        item->info = info;
        item->title = heap_caps_calloc(1, GAME_WIDTH * GAME_HEIGHT, MALLOC_CAP_SPIRAM);
        if (item->title && title_load(&wad, item->title, item->palette) != ESP_OK) {
            heap_caps_free(item->title);
            item->title = NULL;
        }
        wad_close(&wad);
        item->has_program = stat(info->bin_path, &st) == 0;
        ESP_LOGI(TAG, "%s: found, program %s %s", info->name, info->bin_path,
                 item->has_program ? "found" : "missing");
        if (strcmp(info->name, last) == 0) {
            selected = num_items;
            last_game_found = true;
        }
        num_items++;
    }
}

/**
 * @brief Reads a key from the serial monitor: arrows, Enter or F. \n
 *        Odczytuje klawisz z monitora portu szeregowego: strzałki, Enter albo F.
 *
 * @return Mask of the corresponding button or 0. \n
 *         Maska odpowiadającego mu przycisku albo 0.
 */
static uint32_t read_terminal(void)
{
    static int before, last;        // strzalka to trzy znaki: ESC [ i litera
    int c;

    while ((c = port_read_char()) >= 0) {
        bool arrow = before == 0x1b && last == '[';
        bool second_half = last == '\r' && c == '\n';
        before = last;
        last = c;
        if (arrow) {
            switch (c) {
                case 'A': return MASK(UP);
                case 'B': return MASK(DOWN);
                case 'C': return MASK(RIGHT);
                case 'D': return MASK(LEFT);
            }
        } else if (c == 'f' || c == 'F' || c == '\r' || (c == '\n' && !second_half)) {
            return MASK(FIRE);
        }
    }
    return 0;
}

/**
 * @brief Waits for a button and returns the buttons that have just been pressed. \n
 *        Czeka na przycisk i zwraca przyciski, które zostały właśnie wciśnięte.
 *
 * @param[in] timeout_ms Longest waiting time in milliseconds, 0 = no limit. \n
 *                       Najdłuższy czas czekania w milisekundach, 0 = bez limitu.
 * @return               Button mask, 0 only when the time is up. \n
 *                       Maska przycisków, 0 tylko po upływie czasu.
 */
static uint32_t wait_for_button(uint32_t timeout_ms)
{
    static uint32_t held = UINT32_MAX;      // przycisk trzymany od startu sie nie liczy
    const TickType_t start = xTaskGetTickCount();

    while (true) {
        uint32_t now = port_buttons();
        uint32_t pressed = (now & ~held) | read_terminal();
        held = now;
        if (pressed) {
            return pressed;
        }
        if (timeout_ms && xTaskGetTickCount() - start >= pdMS_TO_TICKS(timeout_ms)) {
            return 0;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/**
 * @brief Runs the selected game. Returns only after an error, when the user has read it. \n
 *        Uruchamia wybraną grę. Wraca tylko po błędzie, gdy użytkownik go przeczyta.
 */
static void run_game(void)
{
    const game_info_t *game = items[selected].info;

    ESP_LOGI(TAG, "Selected: %s", game->name);
    show_game("menuStarting", COLOR_TEXT);
    esp_err_t err = slot_load(game->bin_path, show_progress);
    if (err == ESP_OK) {
        show_game("menuStarting", COLOR_TEXT);
        save_last_game(game->name);
        err = slot_start();
    }
    ESP_LOGE(TAG, "%s: %s", game->bin_path, esp_err_to_name(err));
    show_game(err == ESP_ERR_INVALID_RESPONSE ? "menuBadFile" : "menuFailed", COLOR_ERROR);
    wait_for_button(0);
}

/**
 * @brief Shows the card with the QR code until the user goes to a game, and selects that game. \n
 *        Pokazuje kartę z kodem QR, aż użytkownik przejdzie do gry, i zaznacza tę grę.
 */
static void show_qr_card(void)
{
    uint32_t pressed;

    qrcard_show(true);
    while (!((pressed = wait_for_button(NETWORK_CHECK_MS)) & (MASK_NEXT | MASK_PREVIOUS))) {
        qrcard_show(false);
    }
    qrcard_hide();
    // Za pierwszym razem menu wraca do ostatniej gry, tak jak bez karty z kodem QR.
    if (!last_game_found) {
        selected = pressed & MASK_NEXT ? 0 : num_items - 1;
    }
    last_game_found = false;
}

/**
 * @brief Logs an error and ends the current task. Does not return. \n
 *        Wypisuje błąd i kończy bieżące zadanie. Nie wraca.
 *
 * @param[in] what What failed. \n
 *                 Co się nie udało.
 * @param[in] err  Error code. \n
 *                 Kod błędu.
 */
static void stop(const char *what, esp_err_t err)
{
    ESP_LOGE(TAG, "%s: %s. Check the wiring and include/config.h.", what, esp_err_to_name(err));
    vTaskDelete(NULL);
}

/**
 * @brief Menu task: starts the hardware and handles the selection. \n
 *        Zadanie menu: uruchamia sprzęt i obsługuje wybór gry.
 *
 * @param[in] arg Not used. \n
 *                Nieużywane.
 */
static void menu_task(void *arg)
{
    esp_err_t err;

    canvas = heap_caps_calloc(SCREEN_WIDTH * SCREEN_HEIGHT, sizeof(*canvas), MALLOC_CAP_SPIRAM);
    if (!canvas) {
        stop("Memory", ESP_ERR_NO_MEM);
    }
    if ((err = lcd_init()) != ESP_OK) {
        stop("Display", err);
    }
    if (BUTTONS_ENABLED && (err = buttons_init()) != ESP_OK) {
        stop("Buttons", err);
    }
    // Pamiec ustawien: ostatnia gra i Wi-Fi. Bledy obsluguje wifi_init().
    nvs_flash_init();
    // Laczenie z siecia trwa w tle, a w tym czasie menu czyta karte.
    if (WIFI_ENABLED) {
        if ((err = wifi_init()) != ESP_OK) {
            ESP_LOGW(TAG, "Wi-Fi disabled: %s", esp_err_to_name(err));
        } else if ((err = webpad_init()) != ESP_OK) {
            ESP_LOGW(TAG, "Web pad disabled: %s", esp_err_to_name(err));
        } else if (MULTILOADER_QR_CARD) {
            qr_card = qrcard_init() == ESP_OK;
        }
    }
    while ((err = sdcard_mount()) != ESP_OK) {
        ESP_LOGE(TAG, "SD card: %s. Check the wiring and include/config.h.", esp_err_to_name(err));
        draw_message(SCREEN_WIDTH / 2, (SCREEN_HEIGHT - TEXT_HEIGHT) / 2, "menuNoCard", COLOR_ERROR);
        lcd_show_lines(canvas, 0, SCREEN_HEIGHT);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    find_games();
    if (num_items == 0) {
        memset(canvas, 0, SCREEN_WIDTH * SCREEN_HEIGHT * sizeof(*canvas));
        draw_message(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - TEXT_HEIGHT - 2, "menuNoGames", COLOR_ERROR);
        // Katalog, w ktorym menu szukalo plikow WAD.
        text_draw(canvas, SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 2, MAIN_DIR "/wad",
                  COLOR_TEXT);
        lcd_show_lines(canvas, 0, SCREEN_HEIGHT);
        // Po wymianie karty wystarczy nacisnac dowolny przycisk.
        wait_for_button(0);
        esp_restart();
    }

    if (qr_card) {
        show_qr_card();
    }
    while (true) {
        show_menu();
        uint32_t pressed = wait_for_button(0);
        if (pressed & MASK(FIRE)) {
            if (items[selected].has_program) {
                run_game();
            }
        } else if (pressed & MASK_NEXT) {
            if (qr_card && selected == num_items - 1) {
                show_qr_card();
                continue;
            }
            selected = (selected + 1) % num_items;
        } else if (pressed & MASK_PREVIOUS) {
            if (qr_card && selected == 0) {
                show_qr_card();
                continue;
            }
            selected = (selected + num_items - 1) % num_items;
        }
    }
}

/**
 * @brief Program entry point, called by ESP-IDF. Creates the menu task on core 0. \n
 *        Początek programu, wołany przez ESP-IDF. Tworzy zadanie menu na rdzeniu 0.
 */
void app_main(void)
{
    ESP_LOGI(TAG, "Game menu");
    if (xTaskCreatePinnedToCore(menu_task, "menu", 8 * 1024, NULL, 4, NULL, 0) != pdPASS) {
        ESP_LOGE(TAG, "Not enough memory for the menu task");
    }
}
