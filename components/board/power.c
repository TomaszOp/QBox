// Zasilanie z baterii (plytka Waveshare): przycisk PWR wlacza plytke tylko na czas trzymania,
// potem zasilanie podtrzymuje program przez POWER_PIN_HOLD. Tak samo robia przyklady Waveshare.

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
    static bool ready;          // przycisk puszczono po wlaczeniu plytki
    static int64_t pressed_at;

    if (gpio_get_level(POWER_PIN_BUTTON) != 0) {
        ready = true;
        pressed_at = 0;
    } else if (ready && pressed_at == 0) {
        pressed_at = esp_timer_get_time();
    } else if (ready && esp_timer_get_time() - pressed_at > POWER_OFF_MS * 1000LL) {
        ESP_LOGW("power", "Wylaczanie zasilania z baterii");
        gpio_set_level(POWER_PIN_HOLD, 0);      // plytka zgasnie po puszczeniu przycisku
        ready = false;
    }
}

#else

void power_init(void)
{
}

void power_check(void)
{
}

#endif
