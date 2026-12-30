/**
 * @file power.c
 * @brief EN: Battery power of the Waveshare board.
 *        PL: Zasilanie płytki Waveshare z baterii.
 *
 * EN: The PWR button turns the board on only while it is held. After that the program keeps the power on
 *     with POWER_PIN_HOLD, as the Waveshare examples do.
 * PL: Przycisk PWR włącza płytkę tylko na czas trzymania. Potem zasilanie podtrzymuje program przez
 *     POWER_PIN_HOLD, tak jak w przykładach Waveshare.
 */

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "board_priv.h"
#include "config.h"

#ifdef POWER_PIN_HOLD

void power_init(void)
{
    const gpio_config_t button = {
        .pin_bit_mask = 1ULL << POWER_PIN_BUTTON,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };

    gpio_set_level(POWER_PIN_HOLD, 1);
    gpio_set_direction(POWER_PIN_HOLD, GPIO_MODE_OUTPUT);
    gpio_config(&button);
}

void power_check(void)
{
    /** EN: true = the button has been released after turning the board on.
     *  PL: true = przycisk puszczono po włączeniu płytki. */
    static bool ready;
    /** EN: Time when the button was pressed, in microseconds, 0 = not pressed.
     *  PL: Czas wciśnięcia przycisku, w mikrosekundach, 0 = niewciśnięty. */
    static int64_t pressed_at;

    if (gpio_get_level(POWER_PIN_BUTTON) != 0) {
        ready = true;
        pressed_at = 0;
    } else if (ready && pressed_at == 0) {
        pressed_at = esp_timer_get_time();
    } else if (ready && esp_timer_get_time() - pressed_at > POWER_OFF_MS * 1000LL) {
        ESP_LOGW("power", "Wylaczanie zasilania z baterii");
        gpio_set_level(POWER_PIN_HOLD, 0);      // EN: goes off when the button is released PL: zgaśnie po puszczeniu przycisku
        ready = false;
    }
}

#else

// EN: Boards without battery power do not need these functions.
// PL: Płytki bez zasilania z baterii nie potrzebują tych funkcji.
void power_init(void)
{
}

void power_check(void)
{
}

#endif
