// Adapted from main/esp_parallel.c of Quake-ESP32S3 by recrof
// (https://github.com/recrof/Quake-ESP32S3). Changed 2026-12-30: names, time
// measurements for the diagnostics.
//
// This program is free software; you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation; either version 2 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY. See the LICENSE file.

/**
 * @file parallel.c
 * @brief EN: Splits the drawing of walls between two cores.
 *        PL: Podział rysowania ścian między dwa rdzenie.
 *
 * EN: The helper on core 0 actively waits for jobs only between begin() and end(), because one job takes
 *     tens of microseconds. A job that it did not manage to start is done by the engine itself.
 * PL: Pomocnik na rdzeniu 0 czeka aktywnie na zlecenia tylko między begin() i end(), bo jedno trwa
 *     dziesiątki mikrosekund. Zlecenie, którego nie zdążył zacząć, silnik wykonuje sam.
 */

#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "board.h"
#include "board_priv.h"

/** EN: State of the job: none, waiting for the helper, being done, done.
 *  PL: Stan zlecenia: brak, czeka na pomocnika, w trakcie, wykonane. */
enum { JOB_IDLE, JOB_POSTED, JOB_RUNNING, JOB_DONE };

/** EN: Helper task, NULL = drawing on one core.
 *  PL: Zadanie pomocnika, NULL = rysowanie na jednym rdzeniu. */
static TaskHandle_t s_worker;
/** EN: 1 between begin() and end(): the helper waits for jobs.
 *  PL: 1 między begin() i end(): pomocnik czeka na zlecenia. */
static volatile int s_active;
/** EN: State of the job (JOB_...). Must be in internal memory: atomic operations do not work in PSRAM.
 *  PL: Stan zlecenia (JOB_...). Musi leżeć w pamięci wewnętrznej: operacje atomowe nie działają w PSRAM. */
static volatile uint32_t s_state;
/** EN: Function of the job and its argument.
 *  PL: Funkcja zlecenia i jej argument. */
static void (*volatile s_fn)(void *);
static void *volatile s_arg;

/** EN: Diagnostic counters in cycles: work of core 1, work of core 0, waiting for core 0. Each one is
 *      changed by only one core.
 *  PL: Liczniki do diagnostyki w cyklach: praca rdzenia 1, praca rdzenia 0, czekanie na rdzeń 0. Każdy
 *      zmienia tylko jeden rdzeń. */
static uint64_t s_core1, s_core0, s_wait;
/** EN: Cycle counter at the moment the job was given.
 *  PL: Licznik cykli w chwili zlecenia. */
static uint32_t s_posted;

/**
 * @brief EN: Takes the waiting job. Only one core can succeed.
 *        PL: Zabiera czekające zlecenie. Udaje się to tylko jednemu rdzeniowi.
 *
 * @param to EN: New state of the job.
 *           PL: Nowy stan zlecenia.
 * @return EN: true when the job was still waiting.
 *         PL: true, gdy zlecenie jeszcze czekało.
 */
static bool take(uint32_t to)
{
    uint32_t expected = JOB_POSTED;
    return __atomic_compare_exchange_n(&s_state, &expected, to, false,
                                       __ATOMIC_ACQUIRE, __ATOMIC_RELAXED);
}

/**
 * @brief EN: Helper task on core 0. Sleeps until board_parallel_begin().
 *        PL: Zadanie pomocnika na rdzeniu 0. Śpi do board_parallel_begin().
 *
 * @param arg EN: Not used.
 *            PL: Nieużywany.
 */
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
    // EN: The lowest useful priority: display and sound always go first.
    // PL: Najniższy użyteczny priorytet: ekran i dźwięk zawsze mają pierwszeństwo.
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

    // EN: The helper has not started yet: do its part here.
    // PL: Pomocnik jeszcze nie zaczął: jego część wykonujemy tutaj.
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
    // EN: Called by the engine between frames, so core 0 is not drawing anything now.
    // PL: Wołane z silnika między klatkami, więc rdzeń 0 nic teraz nie rysuje.
    *core1 = s_core1 / BOARD_CYCLES_PER_US;
    *core0 = s_core0 / BOARD_CYCLES_PER_US;
    *wait = s_wait / BOARD_CYCLES_PER_US;
}
