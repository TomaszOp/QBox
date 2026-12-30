/**
 * @file diag.c
 * @brief EN: Diagnostics for the console: core load, free memory and network.
 *        PL: Diagnostyka na konsolę: obciążenie rdzeni, wolna pamięć i sieć.
 *
 * EN: The LOG_... switches are in include/config.h. Needs CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
 *     (sdkconfig.defaults).
 * PL: Włączniki LOG_... są w include/config.h. Wymaga CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
 *     (sdkconfig.defaults).
 */

#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

#include "board.h"
#include "board_priv.h"
#include "net/wifi.h"

/** EN: Task whose processor time is measured.
 *  PL: Zadanie, którego czas procesora jest mierzony. */
typedef struct {
    /** EN: Name of the task in FreeRTOS.
     *  PL: Nazwa zadania w FreeRTOS. */
    const char *name;
    /** EN: Handle found by the name, NULL = not found yet.
     *  PL: Uchwyt znaleziony po nazwie, NULL = jeszcze nie znaleziony. */
    TaskHandle_t task;
    /** EN: Time counter from the previous call, in microseconds.
     *  PL: Licznik czasu z poprzedniego wywołania, w mikrosekundach. */
    uint32_t last;
} usage_t;

/**
 * @brief EN: Computes the processor time of a task since the previous call.
 *        PL: Liczy czas procesora zadania od poprzedniego wywołania.
 *
 * @param u       EN: Task.
 *                PL: Zadanie.
 * @param elapsed EN: Time since the previous call, in microseconds.
 *                PL: Czas od poprzedniego wywołania, w mikrosekundach.
 * @return EN: Percent of one core, 0 when there is no such task.
 *         PL: Procent jednego rdzenia, 0, gdy nie ma takiego zadania.
 */
static float usage(usage_t *u, uint32_t elapsed)
{
    if (!u->task) {
        u->task = xTaskGetHandle(u->name);
        if (!u->task) {
            return 0;
        }
    }
    TaskStatus_t st;
    // EN: pdFALSE and eRunning: faster, without checking the stack and the state of the task.
    // PL: pdFALSE i eRunning: szybciej, bez przeglądania stosu i stanu zadania.
    vTaskGetInfo(u->task, &st, pdFALSE, eRunning);

    const uint32_t now = st.ulRunTimeCounter;
    const float percent = 100.0f * (now - u->last) / elapsed;

    u->last = now;
    return percent > 100 ? 100 : percent;
}

void board_diag_cpu(void)
{
    // EN: Tasks on core 0 and the idle tasks. A core is busy when its idle task is not running.
    // PL: Zadania na rdzeniu 0 i zadania bezczynności. Rdzeń pracuje, gdy jego zadanie bezczynności nie
    //     działa.
    static usage_t idle0, idle1;
    static usage_t lcd = { .name = "lcd" }, audio = { .name = "audio" };
    // EN: Only with OPT_DUAL_CORE. Waiting for jobs is counted too.
    // PL: Tylko z OPT_DUAL_CORE. Liczy się też czekanie na zlecenia.
    static usage_t spans = { .name = "spans" };
    static usage_t wifi = { .name = "wifi" }, tcp = { .name = "tiT" }, httpd = { .name = "httpd" };
    static uint32_t last;       // EN: time of the previous call PL: czas poprzedniego wywołania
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
