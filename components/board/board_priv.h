/**
 * @file board_priv.h
 * @brief EN: Functions shared only by the files of components/board. The engine uses board.h.
 *        PL: Funkcje wspólne tylko dla plików z components/board. Silnik używa board.h.
 */

#ifndef BOARD_PRIV_H
#define BOARD_PRIV_H

#include <stdint.h>

#include "esp_err.h"

/**
 * @brief EN: Starts the display, clears it and starts the task that sends the frames.
 *        PL: Uruchamia ekran, czyści go i uruchamia zadanie wysyłające klatki.
 *
 * @return EN: ESP_OK on success, ESP_ERR_NO_MEM when there is too little memory, or an error of the GPIO or SPI driver.
 *         PL: ESP_OK, gdy się udało, ESP_ERR_NO_MEM przy braku pamięci albo błąd sterownika GPIO lub SPI.
 */
esp_err_t lcd_init(void);

/**
 * @brief EN: Starts the SD card and mounts its FAT file system in BOARD_SD_MOUNT.
 *        PL: Uruchamia kartę SD i montuje jej system plików FAT w BOARD_SD_MOUNT.
 *
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
esp_err_t sdcard_init(void);

/**
 * @brief EN: Sets the button pins as inputs with pull-ups.
 *        PL: Ustawia piny przycisków jako wejścia z podciąganiem.
 *
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
esp_err_t buttons_init(void);

/**
 * @brief EN: Keeps the battery power on. Does nothing on a board without POWER_PIN_HOLD.
 *        PL: Podtrzymuje zasilanie z baterii. Na płytce bez POWER_PIN_HOLD nic nie robi.
 */
void power_init(void);

/**
 * @brief EN: Turns the board off after the power button has been held for a long time. Call it regularly.
 *        PL: Wyłącza płytkę po długim przytrzymaniu przycisku zasilania. Wołać regularnie.
 */
void power_check(void);

/**
 * @brief EN: Reads the physical buttons, without contact bounce.
 *        PL: Odczytuje fizyczne przyciski, bez drgań styków.
 *
 * @return EN: Mask: bit n = button n (BTN_...) is pressed.
 *         PL: Maska: bit n = przycisk n (BTN_...) jest wciśnięty.
 */
uint32_t buttons_read(void);

/**
 * @brief EN: Tells where the buffers from board_alloc_fast() ended up.
 *        PL: Podaje, gdzie trafiły bufory z board_alloc_fast().
 *
 * @return EN: Text for the log: buffer names with the kind of memory.
 *         PL: Tekst do logu: nazwy buforów z rodzajem pamięci.
 */
const char *board_buffer_placement(void);

#endif
