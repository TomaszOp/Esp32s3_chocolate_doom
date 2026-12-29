/**
 * @file
 * @brief Wi-Fi connection: the home network or the ESP32's own network. \n
 *        Połączenie Wi-Fi: sieć domowa albo własna sieć ESP32.
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

/// @brief Network settings. The texts end with a zero. \n
/// Ustawienia sieci. Teksty kończą się zerem.
typedef struct {
    /// @brief true = the ESP32 creates its own network called own_ssid. \n
    /// true = ESP32 tworzy własną sieć o nazwie own_ssid.
    bool own_network;
    /// @brief Device name shown in the router. \n
    /// Nazwa urządzenia widoczna w routerze.
    char name[33];
    /// @brief Own network name. \n
    /// Nazwa własnej sieci.
    char own_ssid[33];
    /// @brief Home network name. \n
    /// Nazwa sieci domowej.
    char ssid[33];
    /// @brief Home network password, empty = open. \n
    /// Hasło sieci domowej, puste = otwarta.
    char password[64];
    /// @brief Own network password, empty = open. \n
    /// Hasło własnej sieci, puste = otwarta.
    char own_password[64];
} wifi_settings_t;

/**
 * @brief Starts Wi-Fi with the settings from the page or from config.h. Connects in the background.
 *        \n
 *        Uruchamia Wi-Fi z ustawieniami ze strony albo z config.h. Łączy się w tle.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t wifi_init(void);

/**
 * @brief Copies the current settings. \n
 *        Kopiuje bieżące ustawienia.
 *
 * @param[out] settings Place for the copy. \n
 *                      Miejsce na kopię.
 */
void wifi_get_settings(wifi_settings_t *settings);

/**
 * @brief Saves the settings permanently. They take effect after wifi_apply(). \n
 *        Zapisuje ustawienia na stałe. Zaczynają działać po wifi_apply().
 *
 * Call it only from the web server task.
 *
 * Wołać tylko z zadania serwera WWW.
 *
 * @param[in] settings New settings. \n
 *                     Nowe ustawienia.
 * @return             ESP_OK or an error code. \n
 *                     ESP_OK albo kod błędu.
 */
esp_err_t wifi_save_settings(const wifi_settings_t *settings);

/**
 * @brief Switches the network to the saved settings. The change happens in the background. \n
 *        Przełącza sieć na zapisane ustawienia. Zmiana odbywa się w tle.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t wifi_apply(void);

/// @brief Connection status. \n
/// Stan połączenia.
typedef enum {
    /// @brief Wi-Fi is not running. \n
    /// Wi-Fi nie działa.
    WIFI_OFF,
    /// @brief Connecting to the home network. \n
    /// Łączenie z siecią domową.
    WIFI_CONNECTING,
    /// @brief Connected to the home network. \n
    /// Połączono z siecią domową.
    WIFI_CONNECTED,
    /// @brief The ESP32's own network is running. \n
    /// Działa własna sieć ESP32.
    WIFI_OWN_NETWORK,
} wifi_status_t;

/// @brief Description of the current connection. \n
/// Opis bieżącego połączenia.
typedef struct {
    /// @brief Connection status. \n
    /// Stan połączenia.
    wifi_status_t status;
    /// @brief Network name. \n
    /// Nazwa sieci.
    char ssid[33];
    /// @brief Address of the ESP32 as text. \n
    /// Adres ESP32 jako tekst.
    char ip[16];
    /// @brief Signal in dBm, only for WIFI_CONNECTED. \n
    /// Sygnał w dBm, tylko dla WIFI_CONNECTED.
    int rssi;
} wifi_state_t;

/**
 * @brief Reads the current connection status. \n
 *        Odczytuje bieżący stan połączenia.
 *
 * @param[out] state Place for the result. \n
 *                   Miejsce na wynik.
 */
void wifi_get_state(wifi_state_t *state);
