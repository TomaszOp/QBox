// Start: sprzet, potem silnik Quake'a w osobnym zadaniu na rdzeniu 1.
//
// WinQuake potrzebuje ogromnego stosu: listy krawedzi, bufor efektu wody
// i katalog PAK to razem ponad 200 KB. Dlatego stos zadania lezy w PSRAM.

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "esp_heap_caps.h"
#include "esp_log.h"

#include "board.h"
#include "quake_main.h"

#define QUAKE_STACK_BYTES (320 * 1024)

static const char *TAG = "main";

static void quake_task(void *arg)
{
    (void)arg;
    quake_main();       // nie wraca
    vTaskDelete(NULL);
}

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
