// Diagnostyka na konsole: obciazenie rdzeni, wolna pamiec i siec. Wlaczniki: LOG_* w include/config.h.
// Wymaga CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS (sdkconfig.defaults).

#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

#include "board.h"
#include "board_priv.h"
#include "net/wifi.h"

// Czas procesora zadania w % od poprzedniego wywolania. Liczniki sa w us.
typedef struct {
    const char *name;
    TaskHandle_t task;
    uint32_t last;
} usage_t;

static float usage(usage_t *u, uint32_t elapsed)
{
    if (!u->task) {
        u->task = xTaskGetHandle(u->name);
        if (!u->task) {
            return 0;
        }
    }
    TaskStatus_t st;
    // pdFALSE i eRunning: bez przegladania stosu i stanu zadania, szybciej
    vTaskGetInfo(u->task, &st, pdFALSE, eRunning);

    const uint32_t now = st.ulRunTimeCounter;
    const float percent = 100.0f * (now - u->last) / elapsed;

    u->last = now;
    return percent > 100 ? 100 : percent;
}

void board_diag_cpu(void)
{
    static usage_t idle0, idle1;
    static usage_t lcd = { .name = "lcd" }, audio = { .name = "audio" };
    static usage_t spans = { .name = "spans" };     // tylko z OPT_DUAL_CORE, liczy sie tez czekanie na zlecenia
    static usage_t wifi = { .name = "wifi" }, tcp = { .name = "tiT" }, httpd = { .name = "httpd" };
    static uint32_t last;
    const uint32_t now = (uint32_t)esp_timer_get_time();
    const uint32_t elapsed = now - last;

    if (elapsed == 0) {
        return;
    }
    idle0.task = xTaskGetIdleTaskHandleForCore(0);
    idle1.task = xTaskGetIdleTaskHandleForCore(1);
    last = now;

    const float free0 = usage(&idle0, elapsed), free1 = usage(&idle1, elapsed);
    const float lcd_use = usage(&lcd, elapsed), audio_use = usage(&audio, elapsed);
    const float spans_use = usage(&spans, elapsed);
    const float net_use = usage(&wifi, elapsed) + usage(&tcp, elapsed) + usage(&httpd, elapsed);

    printf("[diag] rdzen 0: %.0f%% (ekran %.0f%%, dzwiek %.0f%%, sciany %.0f%%, siec %.0f%%), rdzen 1: %.0f%% (silnik)\n",
           100 - free0, lcd_use, audio_use, spans_use, net_use, 100 - free1);
}

void board_diag_memory(void)
{
    const uint32_t internal = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    printf("[diag] wolne KB: wewn. %u (min %u, najw. blok %u), PSRAM %u (min %u, najw. blok %u)\n",
           (unsigned)heap_caps_get_free_size(internal) / 1024,
           (unsigned)heap_caps_get_minimum_free_size(internal) / 1024,
           (unsigned)heap_caps_get_largest_free_block(internal) / 1024,
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024,
           (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024,
           (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) / 1024);
    printf("[diag] bufory: %s\n", board_buffer_placement());
}

void board_diag_wifi(void)
{
    wifi_state_t state;

    wifi_get_state(&state);
    switch (state.status) {
        case WIFI_OFF:
            printf("[diag] Wi-Fi: nie dziala\n");
            break;
        case WIFI_CONNECTING:
            printf("[diag] Wi-Fi: laczenie z %s\n", state.ssid);
            break;
        case WIFI_CONNECTED:
            printf("[diag] Wi-Fi: %s, pad http://%s, sygnal %d dBm\n", state.ssid, state.ip, state.rssi);
            break;
        case WIFI_OWN_NETWORK:
            printf("[diag] Wi-Fi: wlasna siec %s, pad http://%s\n", state.ssid, state.ip);
            break;
    }
}
