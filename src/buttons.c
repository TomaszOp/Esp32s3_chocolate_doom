/**
 * @file
 * @brief Reading of physical buttons with contact debouncing. \n
 *        Odczyt fizycznych przycisków z eliminacją drgań styków.
 */

#include "buttons.h"

#include "config.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "game_port.h"

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "buttons";

/// @brief After a change the button is ignored for this long, in microseconds (contact bounce). \n
/// Tyle mikrosekund po zmianie stanu przycisk jest ignorowany (drgania styków).
#define DEBOUNCE_US     15000

/// @brief GPIO number of each button, -1 = no button. \n
/// Numer GPIO każdego przycisku, -1 = brak przycisku.
static const int8_t pins[PORT_BTN_COUNT] = {
    [PORT_BTN_UP] = BTN_PIN_UP,
    [PORT_BTN_DOWN] = BTN_PIN_DOWN,
    [PORT_BTN_LEFT] = BTN_PIN_LEFT,
    [PORT_BTN_RIGHT] = BTN_PIN_RIGHT,
    [PORT_BTN_FIRE] = BTN_PIN_FIRE,
    [PORT_BTN_USE] = BTN_PIN_USE,
    [PORT_BTN_JUMP] = BTN_PIN_JUMP,
    [PORT_BTN_STRAFE] = BTN_PIN_STRAFE,
    [PORT_BTN_WEAPON] = BTN_PIN_WEAPON,
    [PORT_BTN_INV_NEXT] = BTN_PIN_INV_NEXT,
    [PORT_BTN_INV_USE] = BTN_PIN_INV_USE,
    [PORT_BTN_MENU] = BTN_PIN_MENU,
    [PORT_BTN_FLY_DOWN] = -1,
};

/// @brief Button names for the log. \n
/// Nazwy przycisków do logu.
static const char *const names[PORT_BTN_COUNT] = {
    [PORT_BTN_UP] = "UP",
    [PORT_BTN_DOWN] = "DOWN",
    [PORT_BTN_LEFT] = "LEFT",
    [PORT_BTN_RIGHT] = "RIGHT",
    [PORT_BTN_FIRE] = "FIRE",
    [PORT_BTN_USE] = "USE",
    [PORT_BTN_JUMP] = "JUMP",
    [PORT_BTN_STRAFE] = "STRAFE",
    [PORT_BTN_WEAPON] = "WEAPON",
    [PORT_BTN_INV_NEXT] = "INV_NEXT",
    [PORT_BTN_INV_USE] = "INV_USE",
    [PORT_BTN_MENU] = "MENU",
};

esp_err_t buttons_init(void)
{
    int count = 0;
    gpio_config_t config = {
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    for (int i = 0; i < PORT_BTN_COUNT; i++) {
        if (pins[i] >= 0) {
            config.pin_bit_mask |= 1ULL << pins[i];
            count++;
        }
    }
    if (count == 0) {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(gpio_config(&config), TAG, "GPIO");
    ESP_LOGI(TAG, "%d buttons enabled", count);

    // Chwila na podciagniecie pinow. Przycisk wcisniety juz teraz to zwykle
    // zwarcie do masy albo pin zajety przez cos innego.
    esp_rom_delay_us(100);
    for (int i = 0; i < PORT_BTN_COUNT; i++) {
        if (pins[i] >= 0 && gpio_get_level(pins[i]) == 0) {
            ESP_LOGW(TAG, "GPIO %d (%s) is low at startup, check the wiring", pins[i], names[i]);
        }
    }
    return ESP_OK;
}

uint32_t buttons_read(void)
{
    static uint32_t state;
    static int64_t changed_at[PORT_BTN_COUNT];
    int64_t now = esp_timer_get_time();

    for (int i = 0; i < PORT_BTN_COUNT; i++) {
        if (pins[i] < 0) {
            continue;
        }
        uint32_t pressed = gpio_get_level(pins[i]) == 0;
        if (pressed != ((state >> i) & 1) && now - changed_at[i] > DEBOUNCE_US) {
            state ^= 1u << i;
            changed_at[i] = now;
        }
    }
#if defined(GAME_HERETIC) || defined(GAME_STRIFE)
    // Lot w dol, a w Strife misja, nie ma wlasnego przycisku, zastepuje go STRAFE razem z JUMP.
    const uint32_t down = 1u << PORT_BTN_STRAFE | 1u << PORT_BTN_JUMP;
    if ((state & down) == down) {
        return (state & ~down) | 1u << PORT_BTN_FLY_DOWN;
    }
#endif
    return state;
}
