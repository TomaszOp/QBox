// Ekran ILI9341 albo ST7789 po SPI (LCD_DRIVER w config.h). Klatka 8-bit jest zamieniana na RGB565 paskami w pamieci
// wewnetrznej: gdy DMA wysyla jeden pasek, rdzen 0 przygotowuje nastepny.

#include <stdbool.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_timer.h"

#include "board.h"
#include "config.h"
#include "board_priv.h"

#define FRAME_W         320     // najwiekszy obraz z silnika
#define FRAME_H         240

// Rozmiar ekranu po obrocie
#define LCD_QUARTER     (LCD_ROTATION == LCD_ROTATE_90 || LCD_ROTATION == LCD_ROTATE_270)
#define LCD_W           (LCD_QUARTER ? LCD_HEIGHT : LCD_WIDTH)
#define LCD_H           (LCD_QUARTER ? LCD_WIDTH : LCD_HEIGHT)

#define STRIPE_LINES    20
#define STRIPE_PIXELS   (LCD_W * STRIPE_LINES)

_Static_assert(LCD_ROTATION == LCD_ROTATE_0 || LCD_ROTATION == LCD_ROTATE_90
               || LCD_ROTATION == LCD_ROTATE_180 || LCD_ROTATION == LCD_ROTATE_270,
               "LCD_ROTATION: LCD_ROTATE_0, LCD_ROTATE_90, LCD_ROTATE_180 albo LCD_ROTATE_270");
#if LCD_SCALING
_Static_assert(LCD_PICTURE_WIDTH <= LCD_W && LCD_PICTURE_HEIGHT <= LCD_H,
               "LCD_PICTURE_WIDTH i LCD_PICTURE_HEIGHT musza sie zmiescic na ekranie po obrocie");
#else
_Static_assert(LCD_W == FRAME_W && LCD_H == FRAME_H,
               "Ekran inny niz 320x240 w poziomie wymaga LCD_SCALING 1");
#endif

// Polozenie obrazu. Obrot o 180 stopni odwraca kolumny i wiersze pamieci ekranu,
// a o 90 i 270 tylko jedno z nich.
#define SWAP            (LCD_SWAP_XY != LCD_QUARTER)
#define FLIP_COLUMNS    (LCD_ROTATION == LCD_ROTATE_180 \
                         || LCD_ROTATION == (LCD_SWAP_XY ? LCD_ROTATE_270 : LCD_ROTATE_90))
#define FLIP_ROWS       (LCD_ROTATION == LCD_ROTATE_180 \
                         || LCD_ROTATION == (LCD_SWAP_XY ? LCD_ROTATE_90 : LCD_ROTATE_270))

// Rejestr MADCTL, taki sam w obu ukladach: 0x20 = zamiana osi, 0x40 i 0x80 = odbicia, 0x08 = kolejnosc BGR
#define LCD_MADCTL      ((SWAP ? 0x20 : 0) | (LCD_MIRROR_X != FLIP_COLUMNS ? 0x40 : 0) \
                         | (LCD_MIRROR_Y != FLIP_ROWS ? 0x80 : 0) | (LCD_COLOR_BGR ? 0x08 : 0))

#if LCD_SCALING
// Pamiec ILI9341 i ST7789 ma 240 kolumn i 320 wierszy, a ekran moze byc mniejszy. Po odwroceniu
// adresy licza sie od jej drugiego konca.
#define GAP_COL         (LCD_SWAP_XY ? LCD_GAP_Y : LCD_GAP_X)
#define GAP_ROW         (LCD_SWAP_XY ? LCD_GAP_X : LCD_GAP_Y)
#define COLUMN          (FLIP_COLUMNS ? 240 - (LCD_SWAP_XY ? LCD_HEIGHT : LCD_WIDTH) - GAP_COL : GAP_COL)
#define ROW             (FLIP_ROWS ? 320 - (LCD_SWAP_XY ? LCD_WIDTH : LCD_HEIGHT) - GAP_ROW : GAP_ROW)
#define OFFSET_X        (SWAP ? ROW : COLUMN)
#define OFFSET_Y        (SWAP ? COLUMN : ROW)
#else
#define OFFSET_X        0
#define OFFSET_Y        0
#endif

static const char *TAG = "lcd";

static spi_device_handle_t s_spi;
static uint16_t *s_stripe[2];

static uint8_t *s_frame;            // kopia klatki, na ktorej pracuje zadanie LCD
static uint16_t s_palette[256];
static int s_width, s_height;
static int s_lines;                 // tyle linii od gory wysyla zadanie LCD, reszta sie nie zmienila
static SemaphoreHandle_t s_idle, s_go;
static volatile uint32_t s_wait_us, s_send_us;     // do diagnostyki
static uint32_t s_lines_sent;

// Pole user transakcji = stan linii DC (0 komenda, 1 dane)
static void IRAM_ATTR set_dc(spi_transaction_t *t)
{
    gpio_set_level(LCD_PIN_DC, (uint32_t)t->user);
}

static void send(int dc, const void *data, size_t len)
{
    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data,
        .user = (void *)dc,
    };
    if (len == 0) {
        return;
    }
    if (len <= 4) {
        t.flags = SPI_TRANS_USE_TXDATA;
        memcpy(t.tx_data, data, len);
    }
    ESP_ERROR_CHECK(spi_device_polling_transmit(s_spi, &t));
}

static void command(uint8_t cmd, const void *data, size_t len)
{
    send(0, &cmd, 1);
    send(1, data, len);
}

static void set_window(int x0, int y0, int x1, int y1)
{
    x0 += OFFSET_X;
    x1 += OFFSET_X;
    y0 += OFFSET_Y;
    y1 += OFFSET_Y;
    const uint8_t col[4] = { x0 >> 8, x0, x1 >> 8, x1 };
    const uint8_t row[4] = { y0 >> 8, y0, y1 >> 8, y1 };

    command(0x2A, col, 4);
    command(0x2B, row, 4);
    command(0x2C, NULL, 0);
}

// The start values of the ILI9341 below are the same as in the Adafruit_ILI9341 library
// (https://github.com/adafruit/Adafruit_ILI9341, initcmd in Adafruit_ILI9341.cpp).
// The header of that file, which has to be kept:
/*
 * @file Adafruit_ILI9341.cpp
 *
 * @mainpage Adafruit ILI9341 TFT Displays
 *
 * @section intro_sec Introduction
 *
 * This is the documentation for Adafruit's ILI9341 driver for the
 * Arduino platform.
 *
 * This library works with the Adafruit 2.8" Touch Shield V2 (SPI)
 *    http://www.adafruit.com/products/1651
 *
 * Adafruit 2.4" TFT LCD with Touchscreen Breakout w/MicroSD Socket - ILI9341
 *    https://www.adafruit.com/product/2478
 *
 * 2.8" TFT LCD with Touchscreen Breakout Board w/MicroSD Socket - ILI9341
 *    https://www.adafruit.com/product/1770
 *
 * 2.2" 18-bit color TFT LCD display with microSD card breakout - ILI9340
 *    https://www.adafruit.com/product/1770
 *
 * TFT FeatherWing - 2.4" 320x240 Touchscreen For All Feathers
 *    https://www.adafruit.com/product/3315
 *
 * These displays use SPI to communicate, 4 or 5 pins are required
 * to interface (RST is optional).
 *
 * Adafruit invests time and resources providing this open source code,
 * please support Adafruit and open-source hardware by purchasing
 * products from Adafruit!
 *
 * @section dependencies Dependencies
 *
 * This library depends on <a href="https://github.com/adafruit/Adafruit_GFX">
 * Adafruit_GFX</a> being present on your system. Please make sure you have
 * installed the latest version before using this library.
 *
 * @section author Author
 *
 * Written by Limor "ladyada" Fried for Adafruit Industries.
 *
 * @section license License
 *
 * BSD license, all text here must be included in any redistribution.
 *
 */
static const uint8_t s_init[] = {
    // komenda, liczba bajtow, dane...
#if LCD_DRIVER == LCD_ILI9341
    0xCF, 3,  0x00, 0xC1, 0x30,
    0xED, 4,  0x64, 0x03, 0x12, 0x81,
    0xE8, 3,  0x85, 0x00, 0x78,
    0xCB, 5,  0x39, 0x2C, 0x00, 0x34, 0x02,
    0xF7, 1,  0x20,
    0xEA, 2,  0x00, 0x00,
    0xC0, 1,  0x23,                         // zasilanie
    0xC1, 1,  0x10,
    0xC5, 2,  0x3E, 0x28,                   // VCOM
    0xC7, 1,  0x86,
    0x36, 1,  LCD_MADCTL,
    0x3A, 1,  0x55,                         // RGB565
    0xB1, 2,  0x00, 0x18,                   // odswiezanie 79 Hz
    0xB6, 3,  0x08, 0x82, 0x27,
    0xF2, 1,  0x00,
    0x26, 1,  0x01,
    0xE0, 15, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
              0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00,
    0xE1, 15, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
              0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F,
#elif LCD_DRIVER == LCD_ST7789
    // Jak w sterowniku ESP-IDF: zasilanie i gamma zostaja fabryczne
    0x36, 1,  LCD_MADCTL,
    0x3A, 1,  0x55,                         // RGB565
    0xB0, 2,  0x00, 0xF0,                   // starszy bajt pierwszy
#endif
    LCD_INVERT_COLORS ? 0x21 : 0x20, 0,
};

#if LCD_SCALING
static uint16_t s_column[LCD_PICTURE_WIDTH];    // kolumna klatki dla kazdej kolumny ekranu

// Przelicza linie ekranu od y (liczac od gory obrazu), bez wygladzania
static void scale_lines(uint16_t *dst, int y, int lines)
{
    int previous = -1;

    for (int i = 0; i < lines; i++, dst += LCD_PICTURE_WIDTH) {
        const int line = (y + i) * s_height / LCD_PICTURE_HEIGHT;

        if (line == previous) {
            memcpy(dst, dst - LCD_PICTURE_WIDTH, LCD_PICTURE_WIDTH * sizeof(*dst));
            continue;
        }
        const uint8_t *src = s_frame + line * s_width;
        for (int x = 0; x < LCD_PICTURE_WIDTH; x++) {
            dst[x] = s_palette[src[s_column[x]]];
        }
        previous = line;
    }
}
#endif

static void lcd_task(void *arg)
{
    static spi_transaction_t trans[2];
    spi_transaction_t *done;

    (void)arg;
    for (;;) {
        xSemaphoreTake(s_go, portMAX_DELAY);
        const uint32_t start = (uint32_t)esp_timer_get_time();

#if LCD_SCALING
        // Linia y ekranu pokazuje linie y * s_height / LCD_PICTURE_HEIGHT klatki, stad zaokraglenie w gore
        const int width = LCD_PICTURE_WIDTH;
        const int lines = (s_lines * LCD_PICTURE_HEIGHT + s_height - 1) / s_height;
        const int top = (LCD_H - LCD_PICTURE_HEIGHT) / 2;

        for (int x = 0; x < width; x++) {
            s_column[x] = x * s_width / width;
        }
#else
        const int width = s_width;
        const int lines = s_lines;
        const int top = (LCD_H - s_height) / 2;
        const uint8_t *src = s_frame;
#endif
        const int first = (LCD_W - width) / 2;
        const int stripes = (lines + STRIPE_LINES - 1) / STRIPE_LINES;
        int left = width * lines;

        set_window(first, top, first + width - 1, top + lines - 1);

        for (int i = 0; i < stripes; i++) {
            const int k = i & 1;
            uint16_t *dst = s_stripe[k];
            const int n = left < width * STRIPE_LINES ? left : width * STRIPE_LINES;

            if (i >= 2) {   // ten bufor byl uzyty dwa paski temu
                ESP_ERROR_CHECK(spi_device_get_trans_result(s_spi, &done, portMAX_DELAY));
            }
#if LCD_SCALING
            scale_lines(dst, i * STRIPE_LINES, n / width);
#else
            for (int p = 0; p < n; p++) {
                dst[p] = s_palette[src[p]];
            }
            src += n;
#endif
            left -= n;

            memset(&trans[k], 0, sizeof(trans[k]));
            trans[k].length = n * 16;
            trans[k].tx_buffer = dst;
            trans[k].user = (void *)1;
            ESP_ERROR_CHECK(spi_device_queue_trans(s_spi, &trans[k], portMAX_DELAY));
        }
        for (int i = 0; i < (stripes < 2 ? stripes : 2); i++) {
            ESP_ERROR_CHECK(spi_device_get_trans_result(s_spi, &done, portMAX_DELAY));
        }

        s_send_us += (uint32_t)esp_timer_get_time() - start;
        xSemaphoreGive(s_idle);
    }
}

// Zwraca liczbe linii od gory do ostatniej zmienionej, 0 = klatki sa takie same.
// Porownujemy piksele, wiec menu, konsola i napisy nad paskiem stanu tez sa wykrywane.
static int changed_lines(const uint8_t *last, const uint8_t *next, int width, int height)
{
    while (height > 0 && memcmp(last + (height - 1) * width, next + (height - 1) * width, width) == 0) {
        height--;
    }
    return height;
}

void board_lcd_submit(const uint8_t *fb, int width, int height, const uint16_t *pal565be)
{
    const uint32_t start = (uint32_t)esp_timer_get_time();
    xSemaphoreTake(s_idle, portMAX_DELAY);      // poprzednia klatka juz wyslana
    s_wait_us += (uint32_t)esp_timer_get_time() - start;

    // Zmiana palety dotyczy calego ekranu, w innym razie dol obrazu (pasek stanu) zwykle stoi
    if (width == s_width && height == s_height && memcmp(s_palette, pal565be, sizeof(s_palette)) == 0) {
        s_lines = changed_lines(s_frame, fb, width, height);
    } else {
        s_lines = height;
        s_width = width;
        s_height = height;
        memcpy(s_palette, pal565be, sizeof(s_palette));
    }
    s_lines_sent += s_lines;
    if (s_lines == 0) {
        xSemaphoreGive(s_idle);     // ekran juz pokazuje te klatke
        return;
    }
    memcpy(s_frame, fb, width * s_lines);
    xSemaphoreGive(s_go);
}

uint32_t board_lcd_wait_us(void)
{
    return s_wait_us;
}

uint32_t board_lcd_lines(void)
{
    return s_lines_sent;
}

uint32_t board_lcd_send_us(void)
{
    return s_send_us;
}

static void wake_up(void)
{
    command(0x11, NULL, 0);                     // wyjscie z uspienia
    vTaskDelay(pdMS_TO_TICKS(120));
}

esp_err_t lcd_init(void)
{
    const spi_bus_config_t bus = {
        .mosi_io_num = LCD_PIN_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = LCD_PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = STRIPE_PIXELS * 2,
    };
    const spi_device_interface_config_t dev = {
        .mode = 0,
        .clock_speed_hz = LCD_SPI_HZ,
        .spics_io_num = LCD_PIN_CS,
        .queue_size = 2,
        .flags = SPI_DEVICE_NO_DUMMY,
        .pre_cb = set_dc,
    };
    uint64_t pins = 1ULL << LCD_PIN_DC;

    if (LCD_PIN_RST >= 0) {
        pins |= 1ULL << (LCD_PIN_RST & 63);
    }
    if (LCD_PIN_BL >= 0) {
        pins |= 1ULL << (LCD_PIN_BL & 63);
    }
    const gpio_config_t io = { .pin_bit_mask = pins, .mode = GPIO_MODE_OUTPUT };
    ESP_RETURN_ON_ERROR(gpio_config(&io), TAG, "gpio");

    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "magistrala SPI");
    ESP_RETURN_ON_ERROR(spi_bus_add_device(SPI2_HOST, &dev, &s_spi), TAG, "urzadzenie SPI");

    s_stripe[0] = board_alloc_dma(STRIPE_PIXELS * 2, "lcd pasek 0");
    s_stripe[1] = board_alloc_dma(STRIPE_PIXELS * 2, "lcd pasek 1");
    s_frame = board_alloc_psram(FRAME_W * FRAME_H, "lcd klatka");
    s_idle = xSemaphoreCreateBinary();
    s_go = xSemaphoreCreateBinary();
    if (!s_stripe[0] || !s_stripe[1] || !s_frame || !s_idle || !s_go) {
        return ESP_ERR_NO_MEM;
    }

    if (LCD_PIN_RST >= 0) {
        gpio_set_level(LCD_PIN_RST, 0);
        vTaskDelay(pdMS_TO_TICKS(20));
        gpio_set_level(LCD_PIN_RST, 1);
    } else {
        command(0x01, NULL, 0);
    }
    vTaskDelay(pdMS_TO_TICKS(150));

    if (LCD_DRIVER == LCD_ST7789) {
        wake_up();                              // ustawienia dopiero po wybudzeniu
    }
    for (size_t i = 0; i < sizeof(s_init); i += 2 + s_init[i + 1]) {
        command(s_init[i], &s_init[i + 2], s_init[i + 1]);
    }
    if (LCD_DRIVER == LCD_ILI9341) {
        wake_up();
    }

    set_window(0, 0, LCD_W - 1, LCD_H - 1);     // czarny ekran
    for (int y = 0; y < LCD_H; y += STRIPE_LINES) {
        const int lines = LCD_H - y < STRIPE_LINES ? LCD_H - y : STRIPE_LINES;
        send(1, s_stripe[0], LCD_W * lines * 2);
    }
    command(0x29, NULL, 0);
    if (LCD_PIN_BL >= 0) {
        gpio_set_level(LCD_PIN_BL, LCD_BL_ON_LEVEL);
    }

    xSemaphoreGive(s_idle);
    if (xTaskCreatePinnedToCore(lcd_task, "lcd", 4096, NULL, 5, NULL, 0) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
