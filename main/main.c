/**
 * @file main.c
 * @brief EN: Start of the program: the hardware, then the Quake engine in its own task on core 1.
 *        PL: Start programu: sprzęt, potem silnik Quake'a w osobnym zadaniu na rdzeniu 1.
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "esp_heap_caps.h"
#include "esp_log.h"

#include "board.h"
#include "quake_main.h"

/** EN: Stack size of the engine task. WinQuake needs a huge stack: edge lists, the buffer of the water
 *      effect and the PAK directory are over 200 KB together, so the stack is in PSRAM.
 *  PL: Rozmiar stosu zadania silnika. WinQuake potrzebuje ogromnego stosu: listy krawędzi, bufor efektu
 *      wody i katalog PAK to razem ponad 200 KB, dlatego stos leży w PSRAM. */
#define QUAKE_STACK_BYTES (320 * 1024)

/** EN: Name shown in the log messages of this file.
 *  PL: Nazwa widoczna w komunikatach tego pliku. */
static const char *TAG = "main";

/**
 * @brief EN: Engine task on core 1.
 *        PL: Zadanie silnika na rdzeniu 1.
 *
 * @param arg EN: Not used.
 *            PL: Nieużywany.
 */
static void quake_task(void *arg)
{
    (void)arg;
    quake_main();       // EN: does not return PL: nie wraca
    vTaskDelete(NULL);
}

/**
 * @brief EN: Entry point called by ESP-IDF.
 *        PL: Punkt startowy wołany przez ESP-IDF.
 */
void app_main(void)
{
    ESP_LOGI(TAG, "Wolne: wewn. %u B, PSRAM %u B",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    board_init();

    BaseType_t ok = xTaskCreatePinnedToCoreWithCaps(
        quake_task, "quake", QUAKE_STACK_BYTES, NULL, 5, NULL, 1,
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (ok != pdPASS) {
        ESP_LOGE(TAG, "Brak pamieci na stos silnika - sprawdz, czy PSRAM dziala");
    }
}
