/**
 * @file
 * @brief Reading of physical buttons with contact debouncing. \n
 *        Odczyt fizycznych przycisków z eliminacją drgań styków.
 */

#include "board.h"
#include "board_priv.h"
#include "config.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "buttons";

/// @brief After a change the button is ignored for this long, in microseconds (contact bounce). \n
/// Tyle mikrosekund po zmianie stanu przycisk jest ignorowany (drgania styków).
#define DEBOUNCE_US     15000

/// @brief GPIO number of each button, -1 = no button. \n
/// Numer GPIO każdego przycisku, -1 = brak przycisku.
static const int8_t pins[BTN_COUNT] = {
    [BTN_UP] = BTN_PIN_UP,
    [BTN_DOWN] = BTN_PIN_DOWN,
    [BTN_LEFT] = BTN_PIN_LEFT,
    [BTN_RIGHT] = BTN_PIN_RIGHT,
    [BTN_FIRE] = BTN_PIN_FIRE,
    [BTN_USE] = BTN_PIN_USE,
    [BTN_JUMP] = BTN_PIN_JUMP,
    [BTN_STRAFE] = BTN_PIN_STRAFE,
    [BTN_WEAPON] = BTN_PIN_WEAPON,
    [BTN_STRAFE_R] = BTN_PIN_STRAFE_R,
    [BTN_STRAFE_L] = BTN_PIN_STRAFE_L,
    [BTN_MENU] = BTN_PIN_MENU,
    [BTN_SWIM_DOWN] = -1,         // STRAFE i JUMP razem
    // Te sa tylko na stronie WWW.
    [BTN_PREV_WEAPON] = -1,
    [BTN_LOOK_UP] = -1,
    [BTN_LOOK_DOWN] = -1,
};

/// @brief Button names for the log. \n
/// Nazwy przycisków do logu.
static const char *const names[BTN_COUNT] = {
    [BTN_UP] = "UP",
    [BTN_DOWN] = "DOWN",
    [BTN_LEFT] = "LEFT",
    [BTN_RIGHT] = "RIGHT",
    [BTN_FIRE] = "FIRE",
    [BTN_USE] = "USE",
    [BTN_JUMP] = "JUMP",
    [BTN_STRAFE] = "STRAFE",
    [BTN_WEAPON] = "WEAPON",
    [BTN_STRAFE_R] = "STRAFE_R",
    [BTN_STRAFE_L] = "STRAFE_L",
    [BTN_MENU] = "MENU",
};

esp_err_t buttons_init(void)
{
    int count = 0;
    gpio_config_t config = {
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    for (int i = 0; i < BTN_COUNT; i++) {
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
    for (int i = 0; i < BTN_COUNT; i++) {
        if (pins[i] >= 0 && gpio_get_level(pins[i]) == 0) {
            ESP_LOGW(TAG, "GPIO %d (%s) is low at startup, check the wiring", pins[i], names[i]);
        }
    }
    return ESP_OK;
}

uint32_t buttons_read(void)
{
    static uint32_t state;
    static int64_t changed_at[BTN_COUNT];
    int64_t now = esp_timer_get_time();

    for (int i = 0; i < BTN_COUNT; i++) {
        if (pins[i] < 0) {
            continue;
        }
        uint32_t pressed = gpio_get_level(pins[i]) == 0;
        if (pressed != ((state >> i) & 1) && now - changed_at[i] > DEBOUNCE_US) {
            state ^= 1u << i;
            changed_at[i] = now;
        }
    }
    // Plywanie w dol nie ma wlasnego przycisku, zastepuje go STRAFE razem z JUMP.
    const uint32_t down = 1u << BTN_STRAFE | 1u << BTN_JUMP;
    if ((state & down) == down) {
        return (state & ~down) | 1u << BTN_SWIM_DOWN;
    }
    return state;
}
