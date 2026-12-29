/**
 * @file
 * @brief Web server with the virtual pad and Wi-Fi settings. \n
 *        Serwer WWW z wirtualnym padem i ustawieniami Wi-Fi.
 *
 * - Page: GET / and GET /wifi (src/web/index.html, texts in src/lang)
 * - Pad: WebSocket /ws, text with the mask of pressed buttons written as a decimal number, and while the
 *   stick is used also the turning speed from -100 to 100, for example "1 -35"
 *   (an empty message is answered with the name of the running game)
 * - Wi-Fi: GET and POST /api/wifi, GET /api/scan, POST /api/restart
 *
 * Po polsku:
 * - Strona: GET / i GET /wifi (src/web/index.html, napisy w src/lang)
 * - Pad: WebSocket /ws, tekst z maską wciśniętych przycisków zapisaną dziesiętnie, a przy używaniu
 *   gałki także z prędkością obrotu od -100 do 100, np. "1 -35"
 *   (na pustą wiadomość odpowiedzią jest nazwa działającej gry)
 * - Wi-Fi: GET i POST /api/wifi, GET /api/scan, POST /api/restart
 */

#include "webpad.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "esp_check.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "game_port.h"
#include "language.h"
#include "lwip/sockets.h"
#include "version.h"
#include "wifi.h"

/**
 * @brief Buttons are released after this many milliseconds without a message. \n
 *        Po tylu milisekundach bez wiadomości przyciski są puszczane.
 *
 * The page repeats the state of pressed buttons every 250 ms. This limit works when the phone drops
 * off the network.
 *
 * Strona powtarza stan wciśniętych przycisków co 250 ms. Ten limit działa, gdy telefon zniknie z
 * sieci.
 */
#define RELEASE_MS      1000

/// @brief Length of the button state queue. \n
/// Długość kolejki stanów przycisków.
#define MAX_STATES      8

/// @brief Maximum number of networks read after a scan. \n
/// Największa liczba sieci odczytywanych po szukaniu.
#define MAX_NETWORKS    20

/// @brief Mask of all buttons. \n
/// Maska wszystkich przycisków.
#define ALL_BUTTONS     ((1u << PORT_BTN_COUNT) - 1)

/// @brief Bit of the state in the queue: a finger is on the stick. \n
/// Bit stanu w kolejce: palec jest na gałce.
#define STICK_USED      (1u << 31)

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "www";

/// @brief Place in the page where the server inserts the texts. \n
/// Miejsce strony, w które serwer wstawia napisy.
#define LANGUAGE_MARK       "%LANGUAGE%"

/// @brief Place in the page where the name of the game is inserted. \n
/// Miejsce w stronie, w które wstawiana jest nazwa gry.
#define GAME_MARK           "%GAME%"

/// @brief Place in the page where the program version is inserted. \n
/// Miejsce w stronie, w które wstawiana jest wersja programu.
#define VERSION_MARK        "%VERSION%"

/// @brief Place in the page where WEB_PAD_ANALOG is inserted. \n
/// Miejsce w stronie, w które wstawiane jest WEB_PAD_ANALOG.
#define ANALOG_MARK         "%ANALOG%"

/// @brief Page embedded in the program (src/web/index.html). \n
/// Strona wbudowana w program (src/web/index.html).
extern const char index_html_start[] asm("_binary_index_html_start");

/**
 * @brief Queue of successive button states. \n
 *        Kolejka kolejnych stanów przycisków.
 *
 * Thanks to the queue the game also sees a short tap that started and ended between two frames.
 *
 * Dzięki kolejce gra widzi też krótkie dotknięcie, które zaczęło się i skończyło między dwiema
 * klatkami.
 */
static QueueHandle_t states;

/**
 * @brief State last taken from the queue. Used only by the game task. \n
 *        Stan ostatnio wzięty z kolejki. Używa go tylko zadanie gry.
 */
static uint32_t held;

/**
 * @brief Latest turning speed from the stick, from -100 to 100. \n
 *        Najnowsza prędkość obrotu z gałki, od -100 do 100.
 *
 * It does not go through the queue: the stick changes more often than the game reads, so the queue
 * would delay turning.
 *
 * Nie przechodzi przez kolejkę: gałka zmienia się częściej, niż gra czyta, więc kolejka opóźniałaby
 * obrót.
 */
static volatile int turn_speed;

/// @brief Time of the last message from the pad, in milliseconds. \n
/// Czas ostatniej wiadomości z pada, w milisekundach.
static volatile uint32_t updated_ms;

/// @brief Last state put in the queue. Used only by the server task. \n
/// Ostatni stan włożony do kolejki. Używa go tylko zadanie serwera.
static uint32_t last_state;

/// @brief Connection of the last used pad, -1 = none. Used only by the server task. \n
/// Połączenie ostatnio używanego pada, -1 = brak. Używa go tylko zadanie serwera.
static int pad_socket = -1;

/**
 * @brief Returns the time since startup. \n
 *        Zwraca czas od startu.
 *
 * @return Time in milliseconds. \n
 *         Czas w milisekundach.
 */
static uint32_t time_ms(void)
{
    return esp_timer_get_time() / 1000;
}

uint32_t webpad_buttons(void)
{
    if (!states) {
        return 0;
    }
    if (xQueueReceive(states, &held, 0) != pdTRUE && time_ms() - updated_ms > RELEASE_MS) {
        held = 0;
    }
    return held & ALL_BUTTONS;
}

bool webpad_turn(int *speed)
{
    bool used = (held & STICK_USED) != 0;

    *speed = used ? turn_speed : 0;
    return used;
}

/**
 * @brief Passes a new button state to the game. \n
 *        Przekazuje grze nowy stan przycisków.
 *
 * @param[in] mask Mask of pressed buttons, with STICK_USED when the stick is used. \n
 *                 Maska wciśniętych przycisków, z STICK_USED, gdy używana jest gałka.
 */
static void set_state(uint32_t mask)
{
    updated_ms = time_ms();
    if (mask != last_state) {
        uint32_t oldest;
        if (xQueueSend(states, &mask, 0) != pdTRUE) {
            // Gra dawno nie czytala, np. wczytuje poziom. Najnowszy stan jest wazniejszy.
            xQueueReceive(states, &oldest, 0);
            xQueueSend(states, &mask, 0);
        }
        last_state = mask;
    }
}

/**
 * @brief Receives a message from the pad (WebSocket /ws). \n
 *        Odbiera wiadomość z pada (WebSocket /ws).
 *
 * An empty message is a question about the running game. After the multiloader starts another game,
 * the page stays open in the phone and in this way arranges its buttons for that game.
 *
 * Pusta wiadomość to pytanie o działającą grę. Gdy multiloader uruchomi inną grę, strona zostaje
 * otwarta w telefonie i w ten sposób układa przyciski dla tej gry.
 *
 * @param[in] req HTTP request. \n
 *                Żądanie HTTP.
 * @return        ESP_OK or an error code. \n
 *                ESP_OK albo kod błędu.
 */
static esp_err_t on_pad(httpd_req_t *req)
{
    char text[16] = "";
    httpd_ws_frame_t frame = { .payload = (uint8_t *)text };

    ESP_RETURN_ON_ERROR(httpd_ws_recv_frame(req, &frame, sizeof(text) - 1), TAG, "pad");
    if (frame.type != HTTPD_WS_TYPE_TEXT) {
        return ESP_OK;
    }
    if (!text[0]) {
        httpd_ws_frame_t answer = {
            .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)GAME_NAME, .len = strlen(GAME_NAME)
        };
        return httpd_ws_send_frame(req, &answer);
    }

    char *rest;
    uint32_t mask = strtoul(text, &rest, 10) & ALL_BUTTONS;
    if (*rest == ' ') {
        int speed = atoi(rest);
        turn_speed = speed < -100 ? -100 : speed > 100 ? 100 : speed;
        mask |= STICK_USED;
    }
    set_state(mask);
    pad_socket = httpd_req_to_sockfd(req);
    return ESP_OK;
}

/**
 * @brief Called when a connection closes. Releases the buttons of a pad that has disconnected. \n
 *        Wołana przy zamknięciu połączenia. Puszcza przyciski pada, który się rozłączył.
 *
 * @param[in] server Not used. \n
 *                   Nieużywane.
 * @param[in] socket Connection being closed. \n
 *                   Zamykane połączenie.
 */
static void on_close(httpd_handle_t server, int socket)
{
    if (socket == pad_socket) {
        set_state(0);
        pad_socket = -1;
    }
    close(socket);
}

/**
 * @brief Sends the page with the game name, version, texts and settings inserted (GET / and /wifi). \n
 *        Wysyła stronę ze wstawioną nazwą gry, wersją, napisami i ustawieniami (GET / i /wifi).
 *
 * @param[in] req HTTP request. \n
 *                Żądanie HTTP.
 * @return        ESP_OK or an error code. \n
 *                ESP_OK albo kod błędu.
 */
static esp_err_t on_page(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");

    const char *mark = strstr(index_html_start, GAME_MARK);
    httpd_resp_send_chunk(req, index_html_start, mark - index_html_start);
    httpd_resp_sendstr_chunk(req, GAME_NAME);

    const char *rest = mark + strlen(GAME_MARK);
    mark = strstr(rest, VERSION_MARK);
    httpd_resp_send_chunk(req, rest, mark - rest);
    httpd_resp_sendstr_chunk(req, PROGRAM_VERSION);

    rest = mark + strlen(VERSION_MARK);
    mark = strstr(rest, LANGUAGE_MARK);
    httpd_resp_send_chunk(req, rest, mark - rest);
    httpd_resp_sendstr_chunk(req, language_json);

    rest = mark + strlen(LANGUAGE_MARK);
    mark = strstr(rest, ANALOG_MARK);
    httpd_resp_send_chunk(req, rest, mark - rest);
    httpd_resp_sendstr_chunk(req, WEB_PAD_ANALOG ? "true" : "false");
    httpd_resp_sendstr_chunk(req, mark + strlen(ANALOG_MARK));
    return httpd_resp_sendstr_chunk(req, NULL);
}

/**
 * @brief Sends a short text response. \n
 *        Wysyła krótką odpowiedź tekstową.
 *
 * Errors are sent as keys from the language files, the page shows the actual text.
 *
 * Błędy są wysyłane jako klucze z plików językowych, a właściwy tekst pokazuje strona.
 *
 * @param[in] req    HTTP request. \n
 *                   Żądanie HTTP.
 * @param[in] status HTTP status, for example "200 OK". \n
 *                   Status HTTP, np. "200 OK".
 * @param[in] text   Response text. \n
 *                   Treść odpowiedzi.
 * @return           ESP_OK or an error code. \n
 *                   ESP_OK albo kod błędu.
 */
static esp_err_t send_text(httpd_req_t *req, const char *status, const char *text)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    return httpd_resp_sendstr(req, text);
}

/**
 * @brief Writes text as a JSON string with quotes. \n
 *        Zapisuje tekst jako napis JSON w cudzysłowie.
 *
 * @param[out] out Buffer: 6 bytes for each character and 3 more. \n
 *                 Bufor: 6 bajtów na każdy znak i 3 dodatkowe.
 * @param[in] text Text to write. \n
 *                 Zapisywany tekst.
 * @return         The out buffer. \n
 *                 Bufor out.
 */
static const char *json_string(char *out, const char *text)
{
    char *p = out;

    *p++ = '"';
    for (; *text; text++) {
        unsigned char c = *text;
        if (c < 0x20) {
            p += sprintf(p, "\\u%04x", c);
        } else {
            if (c == '"' || c == '\\') {
                *p++ = '\\';
            }
            *p++ = c;
        }
    }
    strcpy(p, "\"");
    return out;
}

/**
 * @brief Sends the Wi-Fi settings and connection status, without passwords (GET /api/wifi). \n
 *        Wysyła ustawienia Wi-Fi i stan połączenia, bez haseł (GET /api/wifi).
 *
 * @param[in] req HTTP request. \n
 *                Żądanie HTTP.
 * @return        ESP_OK or an error code. \n
 *                ESP_OK albo kod błędu.
 */
static esp_err_t on_wifi_get(httpd_req_t *req)
{
    wifi_settings_t s;
    wifi_state_t state;
    char text[201];
    static const char *const statuses[] = {
        [WIFI_OFF] = "", [WIFI_CONNECTING] = "nowConnecting",
        [WIFI_CONNECTED] = "nowConnected", [WIFI_OWN_NETWORK] = "nowOwn",
    };

    wifi_get_settings(&s);
    wifi_get_state(&state);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    // Hasel nie wysylamy, bo strone moze otworzyc kazdy w tej samej sieci.
    httpd_resp_sendstr_chunk(req, s.own_network ? "{\"own\":true" : "{\"own\":false");
    httpd_resp_sendstr_chunk(req, s.password[0] ? ",\"password\":true" : ",\"password\":false");
    httpd_resp_sendstr_chunk(req, s.own_password[0] ? ",\"own_password\":true" : ",\"own_password\":false");
    httpd_resp_sendstr_chunk(req, ",\"name\":");
    httpd_resp_sendstr_chunk(req, json_string(text, s.name));
    httpd_resp_sendstr_chunk(req, ",\"own_ssid\":");
    httpd_resp_sendstr_chunk(req, json_string(text, s.own_ssid));
    httpd_resp_sendstr_chunk(req, ",\"ssid\":");
    httpd_resp_sendstr_chunk(req, json_string(text, s.ssid));
    // Wartosci pasuja do {0}, {1} i {2} w napisie.
    httpd_resp_sendstr_chunk(req, ",\"now\":[");
    httpd_resp_sendstr_chunk(req, json_string(text, statuses[state.status]));
    httpd_resp_sendstr_chunk(req, ",");
    httpd_resp_sendstr_chunk(req, json_string(text, state.ssid));
    snprintf(text, sizeof(text), ",\"%s\",%d]}", state.ip, state.rssi);
    httpd_resp_sendstr_chunk(req, text);
    return httpd_resp_sendstr_chunk(req, NULL);
}

/**
 * @brief Converts a hexadecimal digit to a number. \n
 *        Zamienia cyfrę szesnastkową na liczbę.
 *
 * @param[in] c Character. \n
 *              Znak.
 * @return      0-15, or -1 when it is not a digit. \n
 *              0-15 albo -1, gdy to nie jest cyfra.
 */
static int hex_digit(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1;
}

/**
 * @brief Reads and decodes a form field. \n
 *        Odczytuje i dekoduje pole formularza.
 *
 * @param[in] body Form body. \n
 *                 Treść formularza.
 * @param[in] key  Field name. \n
 *                 Nazwa pola.
 * @param[out] out Buffer for the value. \n
 *                 Bufor na wartość.
 * @param[in] size Buffer size. \n
 *                 Rozmiar bufora.
 * @return         false when the field is missing or too long. \n
 *                 false, gdy pola nie ma albo jest za długie.
 */
static bool form_value(const char *body, const char *key, char *out, size_t size)
{
    char raw[200];
    size_t n = 0;

    if (httpd_query_key_value(body, key, raw, sizeof(raw)) != ESP_OK) {
        return false;
    }
    for (const char *p = raw; *p; p++) {
        char c = *p == '+' ? ' ' : *p;
        if (c == '%' && hex_digit(p[1]) >= 0 && hex_digit(p[2]) >= 0) {
            c = hex_digit(p[1]) * 16 + hex_digit(p[2]);
            p += 2;
        }
        if (n + 1 >= size || c == 0) {
            return false;
        }
        out[n++] = c;
    }
    out[n] = 0;
    return true;
}

/**
 * @brief Checks whether a form field has the value 1. \n
 *        Sprawdza, czy pole formularza ma wartość 1.
 *
 * @param[in] body Form body. \n
 *                 Treść formularza.
 * @param[in] key  Field name. \n
 *                 Nazwa pola.
 * @return         true when the option is selected. \n
 *                 true, gdy opcja jest zaznaczona.
 */
static bool form_flag(const char *body, const char *key)
{
    char value[4];
    return form_value(body, key, value, sizeof(value)) && strcmp(value, "1") == 0;
}

/**
 * @brief Checks and saves new Wi-Fi settings, then switches the network (POST /api/wifi). \n
 *        Sprawdza i zapisuje nowe ustawienia Wi-Fi, a potem przełącza sieć (POST /api/wifi).
 *
 * @param[in] req HTTP request. \n
 *                Żądanie HTTP.
 * @return        ESP_OK or an error code. \n
 *                ESP_OK albo kod błędu.
 */
static esp_err_t on_wifi_post(httpd_req_t *req)
{
    char body[640];
    char password[64] = "";
    char ssid[33];
    wifi_settings_t s;
    size_t got = 0;

    if (req->content_len >= sizeof(body)) {
        return send_text(req, "400 Bad Request", "errTooLong");
    }
    while (got < req->content_len) {
        int n = httpd_req_recv(req, body + got, req->content_len - got);
        if (n <= 0) {
            return ESP_FAIL;
        }
        got += n;
    }
    body[got] = 0;

    wifi_get_settings(&s);
    s.own_network = form_flag(body, "own");

    bool same_network = true;
    if (s.own_network) {
        if (!form_value(body, "own_ssid", s.own_ssid, sizeof(s.own_ssid)) || !s.own_ssid[0]) {
            return send_text(req, "400 Bad Request", "errSsid");
        }
    } else {
        if (!form_value(body, "name", s.name, sizeof(s.name)) || !s.name[0]) {
            return send_text(req, "400 Bad Request", "errName");
        }
        if (!form_value(body, "ssid", ssid, sizeof(ssid)) || !ssid[0]) {
            return send_text(req, "400 Bad Request", "errSsid");
        }
        same_network = strcmp(ssid, s.ssid) == 0;
        strcpy(s.ssid, ssid);
    }

    char *stored = s.own_network ? s.own_password : s.password;
    if (form_flag(body, "open")) {
        stored[0] = 0;
    } else if (!form_value(body, "password", password, sizeof(password))) {
        return send_text(req, "400 Bad Request", "errPassLong");
    } else if (password[0]) {
        if (strlen(password) < 8) {
            return send_text(req, "400 Bad Request", "errPassShort");
        }
        strcpy(stored, password);
    } else if (!same_network || !stored[0]) {
        // Puste pole zostawia dotychczasowe haslo, ale tylko w tej samej sieci.
        return send_text(req, "400 Bad Request", "errPassEmpty");
    }

    if (wifi_save_settings(&s) != ESP_OK) {
        return send_text(req, "500 Internal Server Error", "errSave");
    }
    ESP_RETURN_ON_ERROR(send_text(req, "200 OK", "OK"), TAG, "response");
    // Odpowiedz musi zdazyc wyjsc, zanim siec sie przelaczy.
    vTaskDelay(pdMS_TO_TICKS(500));
    return wifi_apply();
}

/**
 * @brief Searches for networks and sends their list (GET /api/scan). \n
 *        Szuka sieci i wysyła ich listę (GET /api/scan).
 *
 * @param[in] req HTTP request. \n
 *                Żądanie HTTP.
 * @return        ESP_OK or an error code. \n
 *                ESP_OK albo kod błędu.
 */
static esp_err_t on_scan(httpd_req_t *req)
{
    uint16_t count = MAX_NETWORKS;
    wifi_ap_record_t *list = NULL;
    char name[201], item[260];
    bool first = true;

    if (esp_wifi_scan_start(NULL, true) != ESP_OK) {
        return send_text(req, "503 Service Unavailable", "errBusy");
    }
    list = calloc(count, sizeof(*list));
    if (!list || esp_wifi_scan_get_ap_records(&count, list) != ESP_OK) {
        esp_wifi_clear_ap_list();
        free(list);
        return send_text(req, "500 Internal Server Error", "errScan");
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_sendstr_chunk(req, "[");
    // Lista jest ulozona od najsilniejszego sygnalu.
    for (int i = 0; i < count; i++) {
        bool repeated = list[i].ssid[0] == 0;
        for (int j = 0; j < i && !repeated; j++) {
            repeated = strcmp((char *)list[i].ssid, (char *)list[j].ssid) == 0;
        }
        if (repeated) {
            continue;
        }
        snprintf(item, sizeof(item), "%s{\"ssid\":%s,\"rssi\":%d,\"open\":%s}", first ? "" : ",",
                 json_string(name, (char *)list[i].ssid), list[i].rssi,
                 list[i].authmode == WIFI_AUTH_OPEN ? "true" : "false");
        httpd_resp_sendstr_chunk(req, item);
        first = false;
    }
    free(list);
    httpd_resp_sendstr_chunk(req, "]");
    return httpd_resp_sendstr_chunk(req, NULL);
}

/**
 * @brief Restarts the device (POST /api/restart). Does not return. \n
 *        Restartuje urządzenie (POST /api/restart). Nie wraca.
 *
 * @param[in] req HTTP request. \n
 *                Żądanie HTTP.
 */
static esp_err_t on_restart(httpd_req_t *req)
{
    send_text(req, "200 OK", "OK");
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
}

esp_err_t webpad_init(void)
{
    static const httpd_uri_t handlers[] = {
        { .uri = "/", .method = HTTP_GET, .handler = on_page },
        { .uri = "/wifi", .method = HTTP_GET, .handler = on_page },
        { .uri = "/ws", .method = HTTP_GET, .handler = on_pad, .is_websocket = true },
        { .uri = "/api/wifi", .method = HTTP_GET, .handler = on_wifi_get },
        { .uri = "/api/wifi", .method = HTTP_POST, .handler = on_wifi_post },
        { .uri = "/api/scan", .method = HTTP_GET, .handler = on_scan },
        { .uri = "/api/restart", .method = HTTP_POST, .handler = on_restart },
    };
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server;

    config.core_id = 1;         // na rdzeniu 0 dziala gra
    config.task_priority = 6;   // nad zadaniem ekranu, zeby pad reagowal od razu
    config.stack_size = 6144;
    config.max_open_sockets = 5;
    config.lru_purge_enable = true;
    config.close_fn = on_close;

    states = xQueueCreate(MAX_STATES, sizeof(uint32_t));
    ESP_RETURN_ON_FALSE(states, ESP_ERR_NO_MEM, TAG, "queue");
    ESP_RETURN_ON_ERROR(httpd_start(&server, &config), TAG, "server");
    for (int i = 0; i < sizeof(handlers) / sizeof(handlers[0]); i++) {
        ESP_RETURN_ON_ERROR(httpd_register_uri_handler(server, &handlers[i]), TAG, "URI handler");
    }
    return ESP_OK;
}
