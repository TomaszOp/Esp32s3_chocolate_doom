/**
 * @file
 * @brief Wi-Fi control: connecting, own network and settings in NVS. \n
 *        Obsługa Wi-Fi: łączenie, własna sieć i ustawienia w NVS.
 *
 * The network is switched only in the ESP-IDF event loop, so other tasks send events to it.
 *
 * Sieć jest przełączana tylko w pętli zdarzeń ESP-IDF, dlatego inne zadania wysyłają do niej
 * zdarzenia.
 */

#include "wifi.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_rom_crc.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"

/// @brief After this many microseconds without a connection the ESP32 creates its own network. \n
/// Po tylu mikrosekundach bez połączenia ESP32 tworzy własną sieć.
#define CONNECT_TIMEOUT_US  (15 * 1000 * 1000)

/// @brief How often the connection is checked, in microseconds. \n
/// Co ile mikrosekund sprawdzane jest połączenie.
#define TICK_US             (1000 * 1000)

/// @brief Checks at compile time that a password is empty or has 8-63 characters. \n
/// Sprawdza przy kompilacji, czy hasło jest puste albo ma 8-63 znaki.
#define PASSWORD_OK(p)      (sizeof(p) == 1 || (sizeof(p) >= 9 && sizeof(p) <= 64))
_Static_assert(PASSWORD_OK(WIFI_PASSWORD), "WIFI_PASSWORD: 8-63 characters or empty");
_Static_assert(PASSWORD_OK(WIFI_OWN_PASSWORD), "WIFI_OWN_PASSWORD: 8-63 characters or empty");
_Static_assert(sizeof(WIFI_SSID) <= 33, "WIFI_SSID: at most 32 characters");
_Static_assert(sizeof(WIFI_DEVICE_NAME) >= 2 && sizeof(WIFI_DEVICE_NAME) <= 33, "WIFI_DEVICE_NAME: 1-32 characters");
_Static_assert(sizeof(WIFI_OWN_SSID) >= 2 && sizeof(WIFI_OWN_SSID) <= 33, "WIFI_OWN_SSID: 1-32 characters");

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "wifi";

/// @brief Event group of this module. \n
/// Grupa zdarzeń tego modułu.
ESP_EVENT_DEFINE_BASE(GAME_WIFI);

/// @brief Events of the GAME_WIFI group. \n
/// Zdarzenia grupy GAME_WIFI.
enum {
    /// @brief Switch to new settings. \n
    /// Przejście na nowe ustawienia.
    EVENT_APPLY,
    /// @brief Periodic connection check. \n
    /// Okresowe sprawdzenie połączenia.
    EVENT_TICK
};

/// @brief Settings record in NVS. \n
/// Zapis ustawień w NVS.
typedef struct {
    /// @brief Checksum of the config.h values. Shows whether config.h has changed since the
    /// settings were saved. \n
    /// Suma kontrolna wartości z config.h. Pozwala wykryć, że config.h zmienił się po zapisie.
    uint32_t defaults_crc;
    /// @brief Settings from the page. \n
    /// Ustawienia ze strony.
    wifi_settings_t settings;
} stored_t;

/// @brief Current settings, changed only by the web server. \n
/// Bieżące ustawienia, zmienia je tylko serwer WWW.
static wifi_settings_t settings;

/// @brief Network interface for the home network. \n
/// Interfejs sieciowy dla sieci domowej.
static esp_netif_t *sta_netif;

/// @brief Network interface for the own network. \n
/// Interfejs sieciowy dla własnej sieci.
static esp_netif_t *ap_netif;

/// @brief Settings in use. This variable and the ones below are used only in the event loop. \n
/// Używane ustawienia. Tej zmiennej i kolejnych używa tylko pętla zdarzeń.
static wifi_settings_t active;

/// @brief Timer that sends EVENT_TICK. \n
/// Zegar, który wysyła EVENT_TICK.
static esp_timer_handle_t tick_timer;

/// @brief Time when connecting started, in microseconds. \n
/// Czas rozpoczęcia łączenia, w mikrosekundach.
static int64_t connect_started;

/// @brief true = the own network is running. \n
/// true = działa własna sieć.
static bool own_network;

/// @brief An attempt is in progress, its result will come as an event. \n
/// Próba trwa, wynik przyjdzie jako zdarzenie.
static bool connecting;

/// @brief Connected to the router, maybe still without an address. \n
/// Połączono z routerem, być może jeszcze bez adresu.
static bool associated;

/// @brief The home network has worked since the last change of settings. \n
/// Sieć domowa działała od ostatniej zmiany ustawień.
static bool was_online;

/**
 * @brief Fills in the settings from config.h. \n
 *        Wypełnia ustawienia wartościami z config.h.
 *
 * @param[out] s Place for the settings. \n
 *               Miejsce na ustawienia.
 */
static void default_settings(wifi_settings_t *s)
{
    memset(s, 0, sizeof(*s));
    strcpy(s->name, WIFI_DEVICE_NAME);
    strcpy(s->own_ssid, WIFI_OWN_SSID);
    strcpy(s->ssid, WIFI_SSID);
    strcpy(s->password, WIFI_PASSWORD);
    strcpy(s->own_password, WIFI_OWN_PASSWORD);
    s->own_network = s->ssid[0] == 0;
}

/**
 * @brief Computes the checksum of the config.h values. \n
 *        Liczy sumę kontrolną wartości z config.h.
 *
 * @return CRC32 checksum. \n
 *         Suma kontrolna CRC32.
 */
static uint32_t defaults_crc(void)
{
    wifi_settings_t s;

    default_settings(&s);
    return esp_rom_crc32_le(0, (const uint8_t *)&s, sizeof(s));
}

/**
 * @brief Loads the settings from NVS or takes them from config.h. \n
 *        Wczytuje ustawienia z NVS albo bierze je z config.h.
 */
static void load_settings(void)
{
    nvs_handle_t nvs;
    stored_t stored;
    size_t size = sizeof(stored);

    default_settings(&settings);
    if (nvs_open("wifi", NVS_READONLY, &nvs) != ESP_OK) {
        return;
    }
    if (nvs_get_blob(nvs, "settings", &stored, &size) == ESP_OK && size == sizeof(stored)
        && stored.defaults_crc == defaults_crc()) {
        settings = stored.settings;
        ESP_LOGI(TAG, "Using settings saved on the web page");
    } else {
        ESP_LOGI(TAG, "Using settings from config.h");
    }
    nvs_close(nvs);
}

void wifi_get_settings(wifi_settings_t *s)
{
    *s = settings;
}

esp_err_t wifi_save_settings(const wifi_settings_t *s)
{
    nvs_handle_t nvs;
    stored_t stored = { .defaults_crc = defaults_crc(), .settings = *s };

    ESP_RETURN_ON_ERROR(nvs_open("wifi", NVS_READWRITE, &nvs), TAG, "NVS");
    esp_err_t err = nvs_set_blob(nvs, "settings", &stored, sizeof(stored));
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    if (err == ESP_OK) {
        settings = *s;
    }
    return err;
}

esp_err_t wifi_apply(void)
{
    return esp_event_post(GAME_WIFI, EVENT_APPLY, &settings, sizeof(settings), portMAX_DELAY);
}

/**
 * @brief Sets the device name in the network. It may contain only letters, digits and hyphens. \n
 *        Ustawia nazwę urządzenia w sieci. Może mieć tylko litery, cyfry i myślniki.
 *
 * @param[in] name Name from the settings, other characters become hyphens. \n
 *                 Nazwa z ustawień, inne znaki są zamieniane na myślniki.
 */
static void set_hostname(const char *name)
{
    char host[33];
    size_t i;

    for (i = 0; name[i] && i < sizeof(host) - 1; i++) {
        host[i] = isalnum((unsigned char)name[i]) ? name[i] : '-';
    }
    host[i] = 0;
    esp_netif_set_hostname(sta_netif, host);
}

/**
 * @brief Creates the ESP32's own network. \n
 *        Tworzy własną sieć ESP32.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
static esp_err_t start_own_network(void)
{
    wifi_config_t config = { .ap = { .channel = 1, .max_connection = 3 } };

    own_network = true;
    esp_timer_stop(tick_timer);
    esp_wifi_stop();

    config.ap.ssid_len = strlen(active.own_ssid);
    memcpy(config.ap.ssid, active.own_ssid, config.ap.ssid_len);
    strcpy((char *)config.ap.password, active.own_password);
    config.ap.authmode = active.own_password[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;

    // Tryb klienta zostaje wlaczony tylko po to, zeby strona mogla szukac sieci.
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_APSTA), TAG, "mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &config), TAG, "own network");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start");
    ESP_LOGI(TAG, "Own network \"%s\" (%s), web pad: http://192.168.4.1",
             active.own_ssid, active.own_password[0] ? "password protected" : "open");
    return ESP_OK;
}

/**
 * @brief Starts connecting to the home network. \n
 *        Zaczyna łączenie z siecią domową.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
static esp_err_t start_home_network(void)
{
    wifi_config_t config = {
        .sta = {
            .scan_method = WIFI_ALL_CHANNEL_SCAN,
            .sort_method = WIFI_CONNECT_AP_BY_SIGNAL,
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
        },
    };

    own_network = false;
    associated = false;
    was_online = false;
    esp_timer_stop(tick_timer);
    esp_wifi_stop();

    // Pole ssid nie musi konczyc sie zerem, gdy nazwa ma 32 znaki.
    memcpy(config.sta.ssid, active.ssid, strlen(active.ssid));
    strcpy((char *)config.sta.password, active.password);
    config.sta.threshold.authmode = active.password[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &config), TAG, "home network");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start");
    ESP_LOGI(TAG, "Connecting to \"%s\"", active.ssid);
    connect_started = esp_timer_get_time();
    connecting = esp_wifi_connect() == ESP_OK;
    return esp_timer_start_periodic(tick_timer, TICK_US);
}

/**
 * @brief Starts the network selected in the active settings. \n
 *        Uruchamia sieć wybraną w używanych ustawieniach.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
static esp_err_t start_network(void)
{
    set_hostname(active.name);
    return active.own_network ? start_own_network() : start_home_network();
}

/**
 * @brief Timer function: passes the check to the event loop. \n
 *        Funkcja zegara: przekazuje sprawdzenie do pętli zdarzeń.
 *
 * @param[in] arg Not used. \n
 *                Nieużywane.
 */
static void on_tick(void *arg)
{
    // Funkcje Wi-Fi wolamy z petli zdarzen, nie z zadania zegara.
    esp_event_post(GAME_WIFI, EVENT_TICK, NULL, 0, 0);
}

/**
 * @brief Handles events of this module, the Wi-Fi driver and the network. \n
 *        Obsługuje zdarzenia tego modułu, sterownika Wi-Fi i sieci.
 *
 * @param[in] arg  Not used. \n
 *                 Nieużywane.
 * @param[in] base Event group. \n
 *                 Grupa zdarzeń.
 * @param[in] id   Event number in the group. \n
 *                 Numer zdarzenia w grupie.
 * @param[in] data Event data. \n
 *                 Dane zdarzenia.
 */
static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == GAME_WIFI && id == EVENT_APPLY) {
        active = *(wifi_settings_t *)data;
        if (start_network() != ESP_OK) {
            ESP_LOGE(TAG, "Cannot start the network with the new settings");
        }
    } else if (base == GAME_WIFI && id == EVENT_TICK) {
        if (own_network) {
            return;
        }
        // Gdy siec juz dzialala, probujemy do skutku (np. po restarcie routera).
        if (!was_online && esp_timer_get_time() - connect_started > CONNECT_TIMEOUT_US) {
            ESP_LOGW(TAG, "Could not connect to \"%s\"", active.ssid);
            start_own_network();
        } else if (!associated && !connecting) {
            connecting = esp_wifi_connect() == ESP_OK;
        }
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_CONNECTED) {
        associated = true;
        connecting = false;
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED && !own_network) {
        const wifi_event_sta_disconnected_t *event = data;
        if (event->reason == WIFI_REASON_ASSOC_LEAVE) {
            return;         // sami sie rozlaczylismy, zeby zmienic siec
        }
        associated = false;
        connecting = false;
        ESP_LOGW(TAG, "Not connected to \"%s\" (reason %d%s)", active.ssid, event->reason,
                 event->reason == WIFI_REASON_NO_AP_FOUND ? ": network not found" :
                 event->reason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || event->reason == WIFI_REASON_AUTH_FAIL
                 || event->reason == WIFI_REASON_HANDSHAKE_TIMEOUT ? ": check the password" : "");
        esp_timer_start_periodic(tick_timer, TICK_US);      // blad oznacza, ze juz dziala
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP && !own_network) {
        const ip_event_got_ip_t *event = data;
        was_online = true;
        esp_timer_stop(tick_timer);
        ESP_LOGI(TAG, "Connected to \"%s\", web pad: http://" IPSTR,
                 active.ssid, IP2STR(&event->ip_info.ip));
    }
}

esp_err_t wifi_init(void)
{
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    const esp_timer_create_args_t timer = { .callback = on_tick, .name = "wifi" };

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "NVS");
        err = nvs_flash_init();
    }
    ESP_RETURN_ON_ERROR(err, TAG, "NVS");
    load_settings();
    active = settings;

    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "events");
    sta_netif = esp_netif_create_default_wifi_sta();
    ap_netif = esp_netif_create_default_wifi_ap();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init), TAG, "driver");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "driver");
    ESP_RETURN_ON_ERROR(esp_timer_create(&timer, &tick_timer), TAG, "timer");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(GAME_WIFI, ESP_EVENT_ANY_ID, on_event, NULL), TAG, "events");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL), TAG, "events");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL), TAG, "events");
    if (esp_wifi_set_country_code(WIFI_COUNTRY, true) != ESP_OK) {
        ESP_LOGW(TAG, "Unknown country \"%s\" in WIFI_COUNTRY", WIFI_COUNTRY);
    }
    // Bez usypiania radia przyciski docieraja szybciej.
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "driver");
    return wifi_apply();
}

void wifi_get_state(wifi_state_t *state)
{
    wifi_ap_record_t ap;
    esp_netif_ip_info_t ip = { 0 };
    wifi_mode_t mode;

    memset(state, 0, sizeof(*state));
    if (!sta_netif || !ap_netif || esp_wifi_get_mode(&mode) != ESP_OK) {
        return;
    }
    if (mode == WIFI_MODE_APSTA) {
        state->status = WIFI_OWN_NETWORK;
        strcpy(state->ssid, settings.own_ssid);
        esp_netif_get_ip_info(ap_netif, &ip);
    } else if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK && esp_netif_get_ip_info(sta_netif, &ip) == ESP_OK
               && ip.ip.addr != 0) {
        state->status = WIFI_CONNECTED;
        strcpy(state->ssid, (char *)ap.ssid);
        state->rssi = ap.rssi;
    } else {
        state->status = WIFI_CONNECTING;
        strcpy(state->ssid, settings.ssid);
    }
    esp_ip4addr_ntoa(&ip.ip, state->ip, sizeof(state->ip));
}
