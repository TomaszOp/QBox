/**
 * @file webpad.c
 * @brief EN: Web server with the virtual pad and Wi-Fi settings.
 *        PL: Serwer WWW z wirtualnym padem i ustawieniami Wi-Fi.
 *
 * EN:
 * - Page: GET /, /settings and /wifi (net/web/index.html, texts in net/lang)
 * - Pad: WebSocket /ws, text with the mask of pressed buttons written as a decimal number, and while the
 *   stick is used also the turning speed from -100 to 100, for example "1 -35"
 *   (an empty message is answered with the build mark, the page reloads when it changes)
 * - Wi-Fi: GET and POST /api/wifi, GET /api/scan, POST /api/restart
 *
 * PL:
 * - Strona: GET /, /settings i /wifi (net/web/index.html, napisy w net/lang)
 * - Pad: WebSocket /ws, tekst z maską wciśniętych przycisków zapisaną dziesiętnie, a przy używaniu
 *   gałki także z prędkością obrotu od -100 do 100, np. "1 -35"
 *   (na pustą wiadomość odpowiedzią jest znacznik wersji, strona odświeża się, gdy się zmieni)
 * - Wi-Fi: GET i POST /api/wifi, GET /api/scan, POST /api/restart
 */

#include "webpad.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "esp_app_desc.h"
#include "esp_check.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "board.h"
#include "language.h"
#include "lwip/sockets.h"
#include "version.h"
#include "wifi.h"

/**
 * @brief EN: Buttons are released after this many milliseconds without a message.
 *        PL: Po tylu milisekundach bez wiadomości przyciski są puszczane.
 *
 * EN: The page repeats the state of pressed buttons every 250 ms. This limit works when the phone drops
 *     off the network.
 * PL: Strona powtarza stan wciśniętych przycisków co 250 ms. Ten limit działa, gdy telefon zniknie z
 *     sieci.
 */
#define RELEASE_MS      1000

/** EN: Length of the button state queue.
 *  PL: Długość kolejki stanów przycisków. */
#define MAX_STATES      8

/** EN: Maximum number of networks read after a scan.
 *  PL: Największa liczba sieci odczytywanych po szukaniu. */
#define MAX_NETWORKS    20

/** EN: Mask of all buttons.
 *  PL: Maska wszystkich przycisków. */
#define ALL_BUTTONS     ((1u << BTN_COUNT) - 1)

/** EN: Bit of the state in the queue: a finger is on the stick.
 *  PL: Bit stanu w kolejce: palec jest na gałce. */
#define STICK_USED      (1u << 31)

/** EN: Name of this module in the log.
 *  PL: Nazwa tego modułu w logu. */
static const char *TAG = "www";

/** EN: Place in the page where the server inserts the texts.
 *  PL: Miejsce strony, w które serwer wstawia napisy. */
#define LANGUAGE_MARK       "%LANGUAGE%"

/** EN: Place in the page where the name of the game is inserted.
 *  PL: Miejsce w stronie, w które wstawiana jest nazwa gry. */
#define GAME_MARK           "%GAME%"

/** EN: Place in the page where the program version is inserted.
 *  PL: Miejsce w stronie, w które wstawiana jest wersja programu. */
#define VERSION_MARK        "%VERSION%"

/** EN: Place in the page where WEB_PAD_ANALOG is inserted.
 *  PL: Miejsce w stronie, w które wstawiane jest WEB_PAD_ANALOG. */
#define ANALOG_MARK         "%ANALOG%"

/** EN: Place in the page where the build mark is inserted, before ANALOG_MARK.
 *  PL: Miejsce w stronie, w które wstawiany jest znacznik wersji, przed ANALOG_MARK. */
#define BUILD_MARK          "%BUILD%"

/** EN: Build mark: start of the program checksum, different after every change.
 *  PL: Znacznik wersji: początek sumy kontrolnej programu, inny po każdej zmianie. */
static char build[17];

/** EN: Page embedded in the program (net/web/index.html).
 *  PL: Strona wbudowana w program (net/web/index.html). */
extern const char index_html_start[] asm("_binary_index_html_start");

/**
 * @brief EN: Queue of successive button states.
 *        PL: Kolejka kolejnych stanów przycisków.
 *
 * EN: Thanks to the queue the game also sees a short tap that started and ended between two frames.
 * PL: Dzięki kolejce gra widzi też krótkie dotknięcie, które zaczęło się i skończyło między dwiema
 *     klatkami.
 */
static QueueHandle_t states;

/**
 * @brief EN: State last taken from the queue. Used only by the game task.
 *        PL: Stan ostatnio wzięty z kolejki. Używa go tylko zadanie gry.
 */
static uint32_t held;

/**
 * @brief EN: Latest turning speed from the stick, from -100 to 100.
 *        PL: Najnowsza prędkość obrotu z gałki, od -100 do 100.
 *
 * EN: It does not go through the queue: the stick changes more often than the game reads, so the queue
 *     would delay turning.
 * PL: Nie przechodzi przez kolejkę: gałka zmienia się częściej, niż gra czyta, więc kolejka opóźniałaby
 *     obrót.
 */
static volatile int turn_speed;

/** EN: Time of the last message from the pad, in milliseconds.
 *  PL: Czas ostatniej wiadomości z pada, w milisekundach. */
static volatile uint32_t updated_ms;

/** EN: Last state put in the queue. Used only by the server task.
 *  PL: Ostatni stan włożony do kolejki. Używa go tylko zadanie serwera. */
static uint32_t last_state;

/** EN: Connection of the last used pad, -1 = none. Used only by the server task.
 *  PL: Połączenie ostatnio używanego pada, -1 = brak. Używa go tylko zadanie serwera. */
static int pad_socket = -1;

/**
 * @brief EN: Returns the time since startup.
 *        PL: Zwraca czas od startu.
 *
 * @return EN: Time in milliseconds.
 *         PL: Czas w milisekundach.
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
 * @brief EN: Passes a new button state to the game.
 *        PL: Przekazuje grze nowy stan przycisków.
 *
 * @param mask EN: Mask of pressed buttons, with STICK_USED when the stick is used.
 *             PL: Maska wciśniętych przycisków, z STICK_USED, gdy używana jest gałka.
 */
static void set_state(uint32_t mask)
{
    updated_ms = time_ms();
    if (mask != last_state) {
        uint32_t oldest;
        if (xQueueSend(states, &mask, 0) != pdTRUE) {
            // EN: The game has not read for a while, for example it is loading a level. The newest state matters
            //     more.
            // PL: Gra dawno nie czytała, np. wczytuje poziom. Najnowszy stan jest ważniejszy.
            xQueueReceive(states, &oldest, 0);
            xQueueSend(states, &mask, 0);
        }
        last_state = mask;
    }
}

/**
 * @brief EN: Receives a message from the pad (WebSocket /ws).
 *        PL: Odbiera wiadomość z pada (WebSocket /ws).
 *
 * EN: An empty message is answered with the build mark. In this way the page knows that the connection
 *     still works.
 * PL: Odpowiedzią na pustą wiadomość jest znacznik wersji. Strona wie dzięki temu, że połączenie nadal
 *     działa.
 *
 * @param req EN: HTTP request.
 *            PL: Żądanie HTTP.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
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
            .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)build, .len = strlen(build)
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
 * @brief EN: Called when a connection closes. Releases the buttons of a pad that has disconnected.
 *        PL: Wołana przy zamknięciu połączenia. Puszcza przyciski pada, który się rozłączył.
 *
 * @param server EN: Not used.
 *               PL: Nieużywane.
 * @param socket EN: Connection being closed.
 *               PL: Zamykane połączenie.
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
 * @brief EN: Sends the page with the game name, version, texts and settings inserted (GET /, /settings
 *            and /wifi).
 *        PL: Wysyła stronę ze wstawioną nazwą gry, wersją, napisami i ustawieniami (GET /, /settings i
 *            /wifi).
 *
 * @param req EN: HTTP request.
 *            PL: Żądanie HTTP.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
static esp_err_t on_page(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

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
    mark = strstr(rest, BUILD_MARK);
    httpd_resp_send_chunk(req, rest, mark - rest);
    httpd_resp_sendstr_chunk(req, build);

    rest = mark + strlen(BUILD_MARK);
    mark = strstr(rest, ANALOG_MARK);
    httpd_resp_send_chunk(req, rest, mark - rest);
    httpd_resp_sendstr_chunk(req, WEB_PAD_ANALOG ? "true" : "false");
    httpd_resp_sendstr_chunk(req, mark + strlen(ANALOG_MARK));
    return httpd_resp_sendstr_chunk(req, NULL);
}

/**
 * @brief EN: Sends a short text response.
 *        PL: Wysyła krótką odpowiedź tekstową.
 *
 * EN: Errors are sent as keys from the language files, the page shows the actual text.
 * PL: Błędy są wysyłane jako klucze z plików językowych, a właściwy tekst pokazuje strona.
 *
 * @param req    EN: HTTP request.
 *               PL: Żądanie HTTP.
 * @param status EN: HTTP status, for example "200 OK".
 *               PL: Status HTTP, np. "200 OK".
 * @param text   EN: Response text.
 *               PL: Treść odpowiedzi.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
static esp_err_t send_text(httpd_req_t *req, const char *status, const char *text)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    return httpd_resp_sendstr(req, text);
}

/**
 * @brief EN: Writes text as a JSON string with quotes.
 *        PL: Zapisuje tekst jako napis JSON w cudzysłowie.
 *
 * @param[out] out  EN: Buffer: 6 bytes for each character and 3 more.
 *                  PL: Bufor: 6 bajtów na każdy znak i 3 dodatkowe.
 * @param text EN: Text to write.
 *             PL: Zapisywany tekst.
 * @return EN: The out buffer.
 *         PL: Bufor out.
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
 * @brief EN: Sends the Wi-Fi settings and connection status, without passwords (GET /api/wifi).
 *        PL: Wysyła ustawienia Wi-Fi i stan połączenia, bez haseł (GET /api/wifi).
 *
 * @param req EN: HTTP request.
 *            PL: Żądanie HTTP.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
static esp_err_t on_wifi_get(httpd_req_t *req)
{
    wifi_settings_t s;
    wifi_state_t state;
    char text[201];
    /** EN: Key of the text for each wifi_status_t.
     *  PL: Klucz napisu dla każdego wifi_status_t. */
    static const char *const statuses[] = {
        [WIFI_OFF] = "", [WIFI_CONNECTING] = "nowConnecting",
        [WIFI_CONNECTED] = "nowConnected", [WIFI_OWN_NETWORK] = "nowOwn",
    };

    wifi_get_settings(&s);
    wifi_get_state(&state);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    // EN: Passwords are not sent, because anyone in the same network can open the page.
    // PL: Haseł nie wysyłamy, bo stronę może otworzyć każdy w tej samej sieci.
    httpd_resp_sendstr_chunk(req, s.own_network ? "{\"own\":true" : "{\"own\":false");
    httpd_resp_sendstr_chunk(req, s.password[0] ? ",\"password\":true" : ",\"password\":false");
    httpd_resp_sendstr_chunk(req, s.own_password[0] ? ",\"own_password\":true" : ",\"own_password\":false");
    httpd_resp_sendstr_chunk(req, ",\"name\":");
    httpd_resp_sendstr_chunk(req, json_string(text, s.name));
    httpd_resp_sendstr_chunk(req, ",\"own_ssid\":");
    httpd_resp_sendstr_chunk(req, json_string(text, s.own_ssid));
    httpd_resp_sendstr_chunk(req, ",\"ssid\":");
    httpd_resp_sendstr_chunk(req, json_string(text, s.ssid));
    // EN: The values match {0}, {1} and {2} in the text.
    // PL: Wartości pasują do {0}, {1} i {2} w napisie.
    httpd_resp_sendstr_chunk(req, ",\"now\":[");
    httpd_resp_sendstr_chunk(req, json_string(text, statuses[state.status]));
    httpd_resp_sendstr_chunk(req, ",");
    httpd_resp_sendstr_chunk(req, json_string(text, state.ssid));
    snprintf(text, sizeof(text), ",\"%s\",%d]}", state.ip, state.rssi);
    httpd_resp_sendstr_chunk(req, text);
    return httpd_resp_sendstr_chunk(req, NULL);
}

/**
 * @brief EN: Converts a hexadecimal digit to a number.
 *        PL: Zamienia cyfrę szesnastkową na liczbę.
 *
 * @param c EN: Character.
 *          PL: Znak.
 * @return EN: 0-15, or -1 when it is not a digit.
 *         PL: 0-15 albo -1, gdy to nie jest cyfra.
 */
static int hex_digit(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1;
}

/**
 * @brief EN: Reads and decodes a form field.
 *        PL: Odczytuje i dekoduje pole formularza.
 *
 * @param body EN: Form body.
 *             PL: Treść formularza.
 * @param key  EN: Field name.
 *             PL: Nazwa pola.
 * @param[out] out  EN: Buffer for the value.
 *                  PL: Bufor na wartość.
 * @param size EN: Buffer size.
 *             PL: Rozmiar bufora.
 * @return EN: false when the field is missing or too long.
 *         PL: false, gdy pola nie ma albo jest za długie.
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
 * @brief EN: Checks whether a form field has the value 1.
 *        PL: Sprawdza, czy pole formularza ma wartość 1.
 *
 * @param body EN: Form body.
 *             PL: Treść formularza.
 * @param key  EN: Field name.
 *             PL: Nazwa pola.
 * @return EN: true when the option is selected.
 *         PL: true, gdy opcja jest zaznaczona.
 */
static bool form_flag(const char *body, const char *key)
{
    char value[4];
    return form_value(body, key, value, sizeof(value)) && strcmp(value, "1") == 0;
}

/**
 * @brief EN: Checks and saves new Wi-Fi settings, then switches the network (POST /api/wifi).
 *        PL: Sprawdza i zapisuje nowe ustawienia Wi-Fi, a potem przełącza sieć (POST /api/wifi).
 *
 * @param req EN: HTTP request.
 *            PL: Żądanie HTTP.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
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
        // EN: An empty field keeps the previous password, but only for the same network.
        // PL: Puste pole zostawia dotychczasowe hasło, ale tylko w tej samej sieci.
        return send_text(req, "400 Bad Request", "errPassEmpty");
    }

    if (wifi_save_settings(&s) != ESP_OK) {
        return send_text(req, "500 Internal Server Error", "errSave");
    }
    ESP_RETURN_ON_ERROR(send_text(req, "200 OK", "OK"), TAG, "response");
    // EN: The response has to leave before the network is switched.
    // PL: Odpowiedź musi zdążyć wyjść, zanim sieć się przełączy.
    vTaskDelay(pdMS_TO_TICKS(500));
    return wifi_apply();
}

/**
 * @brief EN: Searches for networks and sends their list (GET /api/scan).
 *        PL: Szuka sieci i wysyła ich listę (GET /api/scan).
 *
 * @param req EN: HTTP request.
 *            PL: Żądanie HTTP.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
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
    // EN: The list starts with the strongest signal.
    // PL: Lista jest ułożona od najsilniejszego sygnału.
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
 * @brief EN: Restarts the device (POST /api/restart). Does not return.
 *        PL: Restartuje urządzenie (POST /api/restart). Nie wraca.
 *
 * @param req EN: HTTP request.
 *            PL: Żądanie HTTP.
 */
static esp_err_t on_restart(httpd_req_t *req)
{
    send_text(req, "200 OK", "OK");
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
}

esp_err_t webpad_init(void)
{
    /** EN: Addresses served by the program and their functions.
     *  PL: Adresy obsługiwane przez program i ich funkcje. */
    static const httpd_uri_t handlers[] = {
        { .uri = "/", .method = HTTP_GET, .handler = on_page },
        { .uri = "/settings", .method = HTTP_GET, .handler = on_page },
        { .uri = "/wifi", .method = HTTP_GET, .handler = on_page },
        { .uri = "/ws", .method = HTTP_GET, .handler = on_pad, .is_websocket = true },
        { .uri = "/api/wifi", .method = HTTP_GET, .handler = on_wifi_get },
        { .uri = "/api/wifi", .method = HTTP_POST, .handler = on_wifi_post },
        { .uri = "/api/scan", .method = HTTP_GET, .handler = on_scan },
        { .uri = "/api/restart", .method = HTTP_POST, .handler = on_restart },
    };
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server;

    config.core_id = 0;         // EN: the game runs on core 1 PL: na rdzeniu 1 działa gra
    // EN: Above the display task, so that the pad reacts at once.
    // PL: Nad zadaniem ekranu, żeby pad reagował od razu.
    config.task_priority = 6;
    config.stack_size = 6144;
    config.max_open_sockets = 5;
    config.lru_purge_enable = true;
    config.close_fn = on_close;

    esp_app_get_elf_sha256(build, sizeof(build));
    states = xQueueCreate(MAX_STATES, sizeof(uint32_t));
    ESP_RETURN_ON_FALSE(states, ESP_ERR_NO_MEM, TAG, "queue");
    ESP_RETURN_ON_ERROR(httpd_start(&server, &config), TAG, "server");
    for (int i = 0; i < sizeof(handlers) / sizeof(handlers[0]); i++) {
        ESP_RETURN_ON_ERROR(httpd_register_uri_handler(server, &handlers[i]), TAG, "URI handler");
    }
    return ESP_OK;
}
