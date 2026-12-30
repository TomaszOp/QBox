// Podzial rysowania scian miedzy dwa rdzenie.
//
// Adapted from main/esp_parallel.c of Quake-ESP32S3 by recrof
// (https://github.com/recrof/Quake-ESP32S3). Changed 2026-12-30: names, time
// measurements for the diagnostics.
//
// This program is free software; you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation; either version 2 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY. See the LICENSE file.
//
// Kod przerobiony z powyzszego pliku. Pracownik na rdzeniu 0 czeka aktywnie
// na zlecenia tylko miedzy begin() i end(), bo jedno trwa dziesiatki
// mikrosekund. Zlecenie, ktorego nie zdazyl zaczac, silnik wykonuje sam.

#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "board.h"
#include "board_priv.h"

enum { JOB_IDLE, JOB_POSTED, JOB_RUNNING, JOB_DONE };

static TaskHandle_t s_worker;
static volatile int s_active;
static volatile uint32_t s_state;       // musi lezec w pamieci wewnetrznej: atomiki nie dzialaja w PSRAM
static void (*volatile s_fn)(void *);
static void *volatile s_arg;

// Do diagnostyki, w cyklach. Kazdy licznik zmienia tylko jeden rdzen.
static uint64_t s_core1, s_core0, s_wait;
static uint32_t s_posted;

static bool take(uint32_t to)
{
    uint32_t expected = JOB_POSTED;
    return __atomic_compare_exchange_n(&s_state, &expected, to, false,
                                       __ATOMIC_ACQUIRE, __ATOMIC_RELAXED);
}

static void worker_task(void *arg)
{
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        while (s_active) {
            if (s_state == JOB_POSTED && take(JOB_RUNNING)) {
                const uint32_t start = board_cycles();
                s_fn(s_arg);
                s_core0 += board_cycles() - start;
                __atomic_store_n(&s_state, JOB_DONE, __ATOMIC_RELEASE);
            }
        }
    }
}

int board_parallel_init(void)
{
    // Najnizszy uzyteczny priorytet: ekran i dzwiek zawsze maja pierwszenstwo
    if (xTaskCreatePinnedToCore(worker_task, "spans", 4096, NULL, 1, &s_worker, 0) != pdPASS) {
        ESP_LOGW("parallel", "brak pamieci, rysowanie na jednym rdzeniu");
        s_worker = NULL;
        return 0;
    }
    return 1;
}

void board_parallel_begin(void)
{
    if (s_worker) {
        s_active = 1;
        xTaskNotifyGive(s_worker);
    }
}

void board_parallel_end(void)
{
    s_active = 0;
}

int board_parallel_post(void (*fn)(void *), void *arg)
{
    if (!s_active) {
        return 0;
    }
    s_fn = fn;
    s_arg = arg;
    __atomic_store_n(&s_state, JOB_POSTED, __ATOMIC_RELEASE);
    s_posted = board_cycles();
    return 1;
}

void board_parallel_finish(void)
{
    uint32_t now = board_cycles();

    if (take(JOB_IDLE)) {
        s_fn(s_arg);
        s_core1 += board_cycles() - s_posted;
        return;
    }
    s_core1 += now - s_posted;
    while (__atomic_load_n(&s_state, __ATOMIC_ACQUIRE) != JOB_DONE) {
    }
    s_wait += board_cycles() - now;
    s_state = JOB_IDLE;
}

void board_parallel_times(uint32_t *core1, uint32_t *core0, uint32_t *wait)
{
    // Wolane z silnika miedzy klatkami, wiec rdzen 0 nic teraz nie rysuje
    *core1 = s_core1 / BOARD_CYCLES_PER_US;
    *core0 = s_core0 / BOARD_CYCLES_PER_US;
    *wait = s_wait / BOARD_CYCLES_PER_US;
}
