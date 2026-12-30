#ifndef BOARD_PRIV_H
#define BOARD_PRIV_H

#include <stdint.h>

#include "esp_err.h"

esp_err_t lcd_init(void);
esp_err_t sdcard_init(void);
esp_err_t buttons_init(void);
void power_init(void);      // power.c: podtrzymanie zasilania z baterii
void power_check(void);     // wylacza plytke po dlugim przytrzymaniu przycisku zasilania
uint32_t buttons_read(void);
const char *board_buffer_placement(void);

#endif
