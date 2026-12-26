/**
 * @file
 * @brief The port functions that the engine uses to talk to the hardware. They are described in
 *        game_port.h. \n
 *        Funkcje port, których silnik używa do rozmowy ze sprzętem. Ich opisy są w game_port.h.
 */

#include <stdio.h>
#include "buttons.h"
#include "config.h"
#include "cpuload.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/uart_ll.h"
#include "hal/usb_serial_jtag_ll.h"
#include "game_port.h"
#include "lcd.h"
#include "memlog.h"
#include "wadflash.h"
#include "webpad.h"
#include "wifi.h"

/// @brief PSRAM left outside the game memory, among others for Wi-Fi and the current song, in
/// bytes. \n
/// PSRAM pozostawiony poza pamięcią gry, m.in. na Wi-Fi i bieżący utwór, w bajtach.
#define PSRAM_RESERVE   (1024 * 1024)

uint32_t port_time_ms(void)
{
    return esp_timer_get_time() / 1000;
}

void port_sleep_ms(int ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void *port_alloc_zone(int *size)
{
    size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);

    if (block <= PSRAM_RESERVE) {
        return NULL;
    }
    *size = (block - PSRAM_RESERVE) & ~1023;
    return heap_caps_malloc(*size, MALLOC_CAP_SPIRAM);
}

/**
 * @brief Prints the Wi-Fi connection status. \n
 *        Wypisuje stan połączenia Wi-Fi.
 */
static void log_wifi(void)
{
    wifi_state_t state;

    wifi_get_state(&state);
    switch (state.status) {
        case WIFI_OFF:
            printf("  Wi-Fi: not running\n");
            break;
        case WIFI_CONNECTING:
            printf("  Wi-Fi: connecting to %s\n", state.ssid);
            break;
        case WIFI_CONNECTED:
            printf("  Wi-Fi: %s, http://%s, signal %d dBm\n", state.ssid, state.ip, state.rssi);
            break;
        case WIFI_OWN_NETWORK:
            printf("  Wi-Fi: own network %s, http://%s\n", state.ssid, state.ip);
            break;
    }
}

void port_log_status(void)
{
    if (LOG_CPU) {
        cpuload_print();
    }
    if (LOG_MEMORY) {
        memlog_print();
        // FreeRTOS w ESP-IDF podaje te wartosc w bajtach.
        printf("  Game stack: at least %u B unused\n", (unsigned)uxTaskGetStackHighWaterMark(NULL));
        if (WIFI_ENABLED) {
            log_wifi();
        }
    }
}

void port_fatal_error(const char *message)
{
    while (true) {
        ESP_LOGE(GAME_NAME, "Game stopped: %s", message);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void port_quit(void)
{
    ESP_LOGI(GAME_NAME, "Game quit, restarting");
    vTaskDelay(pdMS_TO_TICKS(200));
    esp_restart();
}

const uint8_t *port_flash_lump(int lump)
{
    return wadflash_lump(lump);
}

void port_video_frame(const uint8_t *pixels)
{
    lcd_show(pixels);
}

void port_video_palette(const uint8_t *rgb)
{
    lcd_set_palette(rgb);
}

/// @brief Physical buttons from the last port_buttons() call. \n
/// Fizyczne przyciski z ostatniego wywołania port_buttons().
static uint32_t gpio_buttons;

uint32_t port_buttons(void)
{
    gpio_buttons = BUTTONS_ENABLED ? buttons_read() : 0;
    return gpio_buttons | (WIFI_ENABLED ? webpad_buttons() : 0);
}

bool port_turn(int *speed)
{
    // Wcisniety przycisk obrotu jest wazniejszy od galki.
    if (!WIFI_ENABLED || (gpio_buttons & (1u << PORT_BTN_LEFT | 1u << PORT_BTN_RIGHT))) {
        *speed = 0;
        return false;
    }
    return webpad_turn(speed);
}

int port_read_char(void)
{
    uint8_t c = 0;

    // Monitor moze byc podlaczony do USB ukladu albo do UART0 przez konwerter.
    if (usb_serial_jtag_ll_rxfifo_data_available()) {
        usb_serial_jtag_ll_read_rxfifo(&c, 1);
        return c;
    }
    if (uart_ll_get_rxfifo_len(UART_LL_GET_HW(0)) > 0) {
        uart_ll_read_rxfifo(UART_LL_GET_HW(0), &c, 1);
        return c;
    }
    return -1;
}
