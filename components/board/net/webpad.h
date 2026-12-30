/**
 * @file webpad.h
 * @brief EN: Web page with the virtual pad and Wi-Fi settings.
 *        PL: Strona WWW z wirtualnym padem i ustawieniami Wi-Fi.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/**
 * @brief EN: Starts the web server. Call it after wifi_init().
 *        PL: Uruchamia serwer WWW. Wołać po wifi_init().
 *
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
esp_err_t webpad_init(void);

/**
 * @brief EN: Returns the buttons pressed on the page.
 *        PL: Zwraca przyciski wciśnięte na stronie.
 *
 * EN: Each call takes the next state from the queue, so the game also sees short taps.
 * PL: Każde wywołanie bierze z kolejki następny stan, więc gra widzi też krótkie dotknięcia.
 *
 * @return EN: Button mask as in buttons_read(), 0 when the server is not running.
 *         PL: Maska przycisków jak w buttons_read(), 0, gdy serwer nie działa.
 */
uint32_t webpad_buttons(void);

/**
 * @brief EN: Returns the turning speed set with the stick on the page.
 *        PL: Zwraca prędkość obrotu ustawioną gałką na stronie.
 *
 * EN: Refers to the state returned by the last webpad_buttons() call.
 * PL: Dotyczy stanu zwróconego przez ostatnie wywołanie webpad_buttons().
 *
 * @param[out] speed EN: From -100 (left) to 100 (right), 0 when the stick is not used.
 *                   PL: Od -100 (w lewo) do 100 (w prawo), 0, gdy gałka nie jest używana.
 * @return EN: true when a finger is on the stick.
 *         PL: true, gdy palec jest na gałce.
 */
bool webpad_turn(int *speed);
