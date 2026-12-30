/**
 * @file wifi.h
 * @brief EN: Wi-Fi connection: the home network or the ESP32's own network.
 *        PL: Połączenie Wi-Fi: sieć domowa albo własna sieć ESP32.
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

/** EN: Network settings. The texts end with a zero.
 *  PL: Ustawienia sieci. Teksty kończą się zerem. */
typedef struct {
    /** EN: true = the ESP32 creates its own network called own_ssid.
     *  PL: true = ESP32 tworzy własną sieć o nazwie own_ssid. */
    bool own_network;
    /** EN: Device name shown in the router.
     *  PL: Nazwa urządzenia widoczna w routerze. */
    char name[33];
    /** EN: Own network name.
     *  PL: Nazwa własnej sieci. */
    char own_ssid[33];
    /** EN: Home network name.
     *  PL: Nazwa sieci domowej. */
    char ssid[33];
    /** EN: Home network password, empty = open.
     *  PL: Hasło sieci domowej, puste = otwarta. */
    char password[64];
    /** EN: Own network password, empty = open.
     *  PL: Hasło własnej sieci, puste = otwarta. */
    char own_password[64];
} wifi_settings_t;

/**
 * @brief EN: Starts Wi-Fi with the settings from the page or from config.h. Connects in the background.
 *        PL: Uruchamia Wi-Fi z ustawieniami ze strony albo z config.h. Łączy się w tle.
 *
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
esp_err_t wifi_init(void);

/**
 * @brief EN: Copies the current settings.
 *        PL: Kopiuje bieżące ustawienia.
 *
 * @param[out] settings EN: Place for the copy.
 *                      PL: Miejsce na kopię.
 */
void wifi_get_settings(wifi_settings_t *settings);

/**
 * @brief EN: Saves the settings permanently. They take effect after wifi_apply().
 *        PL: Zapisuje ustawienia na stałe. Zaczynają działać po wifi_apply().
 *
 * EN: Call it only from the web server task.
 * PL: Wołać tylko z zadania serwera WWW.
 *
 * @param settings EN: New settings.
 *                 PL: Nowe ustawienia.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
esp_err_t wifi_save_settings(const wifi_settings_t *settings);

/**
 * @brief EN: Switches the network to the saved settings. The change happens in the background.
 *        PL: Przełącza sieć na zapisane ustawienia. Zmiana odbywa się w tle.
 *
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
esp_err_t wifi_apply(void);

/** EN: Connection status.
 *  PL: Stan połączenia. */
typedef enum {
    /** EN: Wi-Fi is not running.
     *  PL: Wi-Fi nie działa. */
    WIFI_OFF,
    /** EN: Connecting to the home network.
     *  PL: Łączenie z siecią domową. */
    WIFI_CONNECTING,
    /** EN: Connected to the home network.
     *  PL: Połączono z siecią domową. */
    WIFI_CONNECTED,
    /** EN: The ESP32's own network is running.
     *  PL: Działa własna sieć ESP32. */
    WIFI_OWN_NETWORK,
} wifi_status_t;

/** EN: Description of the current connection.
 *  PL: Opis bieżącego połączenia. */
typedef struct {
    /** EN: Connection status.
     *  PL: Stan połączenia. */
    wifi_status_t status;
    /** EN: Network name.
     *  PL: Nazwa sieci. */
    char ssid[33];
    /** EN: Address of the ESP32 as text.
     *  PL: Adres ESP32 jako tekst. */
    char ip[16];
    /** EN: Signal in dBm, only for WIFI_CONNECTED.
     *  PL: Sygnał w dBm, tylko dla WIFI_CONNECTED. */
    int rssi;
} wifi_state_t;

/**
 * @brief EN: Reads the current connection status.
 *        PL: Odczytuje bieżący stan połączenia.
 *
 * @param[out] state EN: Place for the result.
 *                   PL: Miejsce na wynik.
 */
void wifi_get_state(wifi_state_t *state);
