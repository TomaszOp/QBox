#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "hal/uart_ll.h"
#include "hal/usb_serial_jtag_ll.h"

#include "board.h"
#include "board_priv.h"
#include "config.h"
#include "net/webpad.h"
#include "net/wifi.h"

// Tyle pamieci wewnetrznej zostawiamy sterownikom i FreeRTOS
#define INTERNAL_RESERVE (56 * 1024)

static const char *TAG = "board";

// Wi-Fi rusza przed silnikiem, bo silnik zajmuje prawie cala pamiec.
// Laczenie z siecia trwa dalej w tle i nie opoznia startu gry.
static void network_init(void)
{
    esp_err_t err;

    // Radio pobiera najwiecej pradu. Gdy zasilanie go nie wytrzymalo, bez tego restarty trwalyby bez konca.
    if (esp_reset_reason() == ESP_RST_BROWNOUT) {
        ESP_LOGE(TAG, "Spadek napiecia zasilania: Wi-Fi wylaczone do nastepnego normalnego startu. "
                      "Uzyj innego kabla, portu USB albo mocniejszego zasilacza.");
    } else if ((err = wifi_init()) != ESP_OK) {
        ESP_LOGW(TAG, "Wi-Fi wylaczone: %s", esp_err_to_name(err));
    } else if ((err = webpad_init()) != ESP_OK) {
        ESP_LOGW(TAG, "Pad WWW wylaczony: %s", esp_err_to_name(err));
    }
}

// ESP-IDF wypisuje domyslnie na oba zlacza. Gdy jedno jest wylaczone w config.h,
// kierujemy stdout prosto na drugie.
static void console_init(void)
{
    if (LOG_UART && LOG_USB) {
        return;
    }
    const char *path = LOG_UART ? "/dev/uart/0" : LOG_USB ? "/dev/secondary" : "/dev/null";
    fflush(stdout);
    freopen(path, "w", stdout);
    freopen(path, "w", stderr);
}

void board_init(void)
{
    power_init();
    console_init();
#if SOUND_DRIVER == SOUND_ES8311
    // Wzmacniacz milczy, dopoki nie ruszy kodek
    gpio_set_level(SOUND_PIN_AMP, 0);
    gpio_set_direction(SOUND_PIN_AMP, GPIO_MODE_OUTPUT);
#endif
    if (BUTTONS_ENABLED) {
        ESP_ERROR_CHECK(buttons_init());
    }
    ESP_ERROR_CHECK(lcd_init());

    esp_err_t err = sdcard_init();
    if (err != ESP_OK) {
        // Silnik i tak wypisze czytelny blad o braku gfx.wad
        ESP_LOGE(TAG, "Karta SD: %s", esp_err_to_name(err));
    }

    if (WIFI_ENABLED) {
        network_init();
    }
}

// Przyciski GPIO z ostatniego wywolania board_buttons()
static uint32_t s_gpio_buttons;

uint32_t board_buttons(void)
{
    power_check();
    s_gpio_buttons = BUTTONS_ENABLED ? buttons_read() : 0;
    return s_gpio_buttons | (WIFI_ENABLED ? webpad_buttons() : 0);
}

int board_turn(int *speed)
{
    // Wcisniety przycisk obrotu jest wazniejszy od galki
    if (!WIFI_ENABLED || (s_gpio_buttons & (1u << BTN_LEFT | 1u << BTN_RIGHT))) {
        *speed = 0;
        return 0;
    }
    return webpad_turn(speed);
}

int64_t board_time_us(void)
{
    return esp_timer_get_time();
}

void board_delay_ms(int ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void board_restart(void)
{
    esp_restart();
}

int board_console_read(char *buf, int len)
{
    int n = 0;

    while (LOG_USB && n < len && usb_serial_jtag_ll_rxfifo_data_available()) {
        usb_serial_jtag_ll_read_rxfifo((uint8_t *)&buf[n++], 1);
    }
    while (LOG_UART && n < len && uart_ll_get_rxfifo_len(UART_LL_GET_HW(0)) > 0) {
        uart_ll_read_rxfifo(UART_LL_GET_HW(0), (uint8_t *)&buf[n++], 1);
    }
    return n;
}

static void *report(void *p, size_t size, const char *name, const char *where)
{
    if (p) {
        ESP_LOGI(TAG, "%-12s %7u B  %s", name, (unsigned)size, where);
    } else {
        ESP_LOGE(TAG, "%-12s %7u B  BRAK PAMIECI", name, (unsigned)size);
    }
    return p;
}

void *board_alloc_psram(size_t size, const char *name)
{
    void *p = heap_caps_aligned_calloc(64, 1, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return report(p, size, name, "PSRAM");
}

void *board_alloc_dma(size_t size, const char *name)
{
    void *p = heap_caps_aligned_calloc(64, 1, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    return report(p, size, name, "wewn. DMA");
}

// Polozenie buforow z board_alloc_fast(), powtarzane w [diag]
static char s_placement[160];

static void note_placement(const char *name, const char *where)
{
    size_t used = strlen(s_placement);
    snprintf(s_placement + used, sizeof(s_placement) - used, "%s%s %s", used ? ", " : "", name, where);
}

const char *board_buffer_placement(void)
{
    return s_placement;
}

void *board_alloc_fast(size_t size, const char *name)
{
    const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;

    if (heap_caps_get_free_size(caps) > size + INTERNAL_RESERVE) {
        void *p = heap_caps_aligned_calloc(16, 1, size, caps);
        if (p) {
            note_placement(name, "wewn.");
            return report(p, size, name, "wewn.");
        }
    }
    note_placement(name, "PSRAM");
    return board_alloc_psram(size, name);
}

void *board_alloc_hunk(size_t max, size_t reserve, size_t *size)
{
    size_t n = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);

    n = n > reserve ? n - reserve : 0;
    if (n > max) {
        n = max;
    }
    n &= ~(size_t)4095;
    *size = n;
    return n ? board_alloc_psram(n, "hunk") : NULL;
}
