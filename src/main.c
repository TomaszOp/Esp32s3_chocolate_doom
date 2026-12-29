/**
 * @file
 * @brief Hexen, Heretic, Doom, Strife and other games on the ESP32-S3: hardware startup and start of the game. \n
 *        Hexen, Heretic, Doom, Strife i inne gry na ESP32-S3: uruchomienie sprzętu i start gry.
 */

#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include "audio.h"
#include "buttons.h"
#include "config.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "game_port.h"
#include "lcd.h"
#include "memlog.h"
#include "sdcard.h"
#include "title.h"
#include "wad.h"
#include "wadflash.h"
#include "webpad.h"
#include "wifi.h"

/// @brief Data file of the game compiled into the program. \n
/// Plik z danymi gry wkompilowanej w program.
#if defined(GAME_HERETIC)
#define WAD_PATH        HERETIC_WAD_PATH
#elif defined(GAME_DOOM2)
#define WAD_PATH        DOOM2_WAD_PATH
#elif defined(GAME_TNT)
#define WAD_PATH        TNT_WAD_PATH
#elif defined(GAME_PLUTONIA)
#define WAD_PATH        PLUTONIA_WAD_PATH
#elif defined(GAME_FREEDOOM1)
#define WAD_PATH        FREEDOOM1_WAD_PATH
#elif defined(GAME_FREEDOOM2)
#define WAD_PATH        FREEDOOM2_WAD_PATH
#elif defined(GAME_HACX)
#define WAD_PATH        HACX_WAD_PATH
#elif defined(GAME_STRIFE)
#define WAD_PATH        STRIFE_WAD_PATH
#elif defined(GAME_DOOM)
#define WAD_PATH        DOOM_WAD_PATH
#else
#define WAD_PATH        HEXEN_WAD_PATH
#endif

/// @brief Directory for the saved games and settings of this game. \n
/// Katalog na zapisy i ustawienia tej gry.
#if defined(GAME_HERETIC)
#define SAVE_DIR        HERETIC_SAVE_DIR
#elif defined(GAME_DOOM2)
#define SAVE_DIR        DOOM2_SAVE_DIR
#elif defined(GAME_TNT)
#define SAVE_DIR        TNT_SAVE_DIR
#elif defined(GAME_PLUTONIA)
#define SAVE_DIR        PLUTONIA_SAVE_DIR
#elif defined(GAME_FREEDOOM1)
#define SAVE_DIR        FREEDOOM1_SAVE_DIR
#elif defined(GAME_FREEDOOM2)
#define SAVE_DIR        FREEDOOM2_SAVE_DIR
#elif defined(GAME_HACX)
#define SAVE_DIR        HACX_SAVE_DIR
#elif defined(GAME_STRIFE)
#define SAVE_DIR        STRIFE_SAVE_DIR
#elif defined(GAME_DOOM)
#define SAVE_DIR        DOOM_SAVE_DIR
#else
#define SAVE_DIR        HEXEN_SAVE_DIR
#endif

/// @brief Stack size of the game task in bytes. \n
/// Rozmiar stosu zadania gry w bajtach.
#define GAME_STACK      (12 * 1024)

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "start";

/// @brief Title picture with the progress bar. \n
/// Obraz tytułowy z paskiem postępu.
static uint8_t *title;

/// @brief Progress bar color: the brightest one in the palette. \n
/// Kolor paska postępu: najjaśniejszy z palety.
static uint8_t bar_color;

/**
 * @brief Shows the title picture from the WAD before the game starts. \n
 *        Pokazuje obraz tytułowy z WAD-u, zanim ruszy gra.
 *
 * @param[in] wad Open WAD file. \n
 *                Otwarty plik WAD.
 */
static void show_title(const wad_t *wad)
{
    uint8_t palette[TITLE_PALETTE_SIZE];

    title = heap_caps_calloc(1, GAME_WIDTH * GAME_HEIGHT, MALLOC_CAP_SPIRAM);
    if (!title || title_load(wad, title, palette) != ESP_OK) {
        return;
    }
    for (int i = 0, best = -1; i < 256; i++) {
        int brightness = palette[i * 3] + palette[i * 3 + 1] + palette[i * 3 + 2];
        if (brightness > best) {
            best = brightness;
            bar_color = i;
        }
    }
    lcd_set_palette(palette);
    lcd_show(title);
}

/**
 * @brief Shows the progress of copying the WAD in the log and on the display. \n
 *        Pokazuje postęp kopiowania WAD-u w logu i na ekranie.
 *
 * @param[in] percent Progress, 0-100. \n
 *                    Postęp, 0-100.
 */
static void show_progress(int percent)
{
    if (percent % 10 == 0) {
        ESP_LOGI(TAG, "Copying WAD to flash: %d%%", percent);
    }
    if (title) {
        for (int y = GAME_HEIGHT - 8; y < GAME_HEIGHT - 4; y++) {
            memset(title + y * GAME_WIDTH + 10, bar_color, (GAME_WIDTH - 20) * percent / 100);
        }
        lcd_show(title);
        lcd_wait();
    }
}

/**
 * @brief Measures the card speed by reading the first 2 MB of the WAD. \n
 *        Mierzy szybkość karty, czytając pierwsze 2 MB WAD-u.
 *
 * @param[in] wad Open WAD file. \n
 *                Otwarty plik WAD.
 */
static void measure_sd_speed(const wad_t *wad)
{
    const size_t size = 2 * 1024 * 1024;
    void *buf = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);

    if (buf) {
        int64_t start = esp_timer_get_time();
        size_t got = game_file_read(wad->fd, 0, buf, size);
        ESP_LOGI(TAG, "SD card: %.0f KB/s", got / 1024.0f / ((esp_timer_get_time() - start) / 1e6f));
        heap_caps_free(buf);
    }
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
 * @brief Game task: starts the hardware, prepares the WAD and runs the game. \n
 *        Zadanie gry: uruchamia sprzęt, przygotowuje WAD i uruchamia grę.
 *
 * @param[in] arg Not used. \n
 *                Nieużywane.
 */
static void game_task(void *arg)
{
    esp_err_t err;
    wad_t wad;

    if ((err = lcd_init()) != ESP_OK) {
        stop("Display", err);
    }
    if (BUTTONS_ENABLED && (err = buttons_init()) != ESP_OK) {
        stop("Buttons", err);
    }
    if ((err = sdcard_mount()) != ESP_OK) {
        stop("SD card", err);
    }
    if ((err = wad_open(&wad, WAD_PATH)) != ESP_OK) {
        stop("File " WAD_PATH, err);
    }
    show_title(&wad);
    measure_sd_speed(&wad);
    if ((err = wadflash_init(&wad, show_progress)) != ESP_OK) {
        stop("WAD copy in flash", err);
    }
    wad_close(&wad);
    lcd_wait();
    heap_caps_free(title);

    // Gra dziala tez bez dzwieku.
    if ((err = audio_init()) != ESP_OK) {
        ESP_LOGW(TAG, "Sound disabled: %s", esp_err_to_name(err));
    }
    // mkdir() tworzy tylko jeden poziom katalogow.
    mkdir(SD_MOUNT_POINT "/" MAIN_DIR, 0777);
    mkdir(SD_SAVE_DIR, 0777);
    if (mkdir(SAVE_DIR, 0777) != 0 && errno != EEXIST) {
        ESP_LOGW(TAG, "Cannot create %s, saved games will not work", SAVE_DIR);
    }
    // Gra zajmuje prawie caly PSRAM, wiec Wi-Fi musi dostac pamiec przed nia.
    // Laczenie z siecia trwa dalej w tle i nie opoznia startu gry.
    if (WIFI_ENABLED) {
        if ((err = wifi_init()) != ESP_OK) {
            ESP_LOGW(TAG, "Wi-Fi disabled: %s", esp_err_to_name(err));
        } else if ((err = webpad_init()) != ESP_OK) {
            ESP_LOGW(TAG, "Web pad disabled: %s", esp_err_to_name(err));
        }
    }
    ESP_LOGI(TAG, "Free internal RAM: %u KB, PSRAM: %u KB",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));

    game_run(WAD_PATH, SAVE_DIR);
}

/**
 * @brief Program entry point, called by ESP-IDF. Creates the game task on core 0. \n
 *        Początek programu, wołany przez ESP-IDF. Tworzy zadanie gry na rdzeniu 0.
 */
void app_main(void)
{
    ESP_LOGI(TAG, "Game: %s", GAME_NAME);
    memlog_start();
    // Gra na rdzeniu 0, ekran i dzwiek na rdzeniu 1.
    if (xTaskCreatePinnedToCore(game_task, "game", GAME_STACK, NULL, 4, NULL, 0) != pdPASS) {
        ESP_LOGE(TAG, "Not enough memory for the game task");
    }
}
