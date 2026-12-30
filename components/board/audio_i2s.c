// Zewnetrzny DAC po I2S.
//
// Mikser Quake'a zaklada karte dzwiekowa z DMA, ktora w kolko odtwarza bufor.
// To zadanie ja udaje: czyta pierscien, podnosi czestotliwosc do 44,1 kHz
// (wiele DAC-ow nie przyjmuje 11025 Hz) i wysyla probki do I2S.

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_log.h"

#include "board.h"
#include "config.h"
#include "es8311.h"

#define CHUNK       64      // ramek miksera na jedna porcje
#define UPSAMPLE    (AUDIO_OUT_RATE / AUDIO_MIX_RATE)

_Static_assert(AUDIO_OUT_RATE % AUDIO_MIX_RATE == 0,
               "AUDIO_OUT_RATE musi byc wielokrotnoscia AUDIO_MIX_RATE");

static const char *TAG = "audio";

static i2s_chan_handle_t s_tx;
static int16_t *s_ring;
static int s_frames;
static volatile int s_pos;

static void audio_task(void *arg)
{
    static int16_t out[CHUNK * UPSAMPLE * 2];
    int prev_l = 0, prev_r = 0;

    (void)arg;
    for (;;) {
        int16_t *in = s_ring + s_pos * 2;
        int16_t *o = out;

        for (int i = 0; i < CHUNK; i++) {
            const int l = in[i * 2], r = in[i * 2 + 1];

            for (int k = 1; k <= UPSAMPLE; k++) {   // interpolacja liniowa
                *o++ = prev_l + (l - prev_l) * k / UPSAMPLE;
                *o++ = prev_r + (r - prev_r) * k / UPSAMPLE;
            }
            prev_l = l;
            prev_r = r;
        }
        // Cisza po odtworzeniu: gdy gra wczytuje poziom, dzwiek sie nie zapetla
        memset(in, 0, CHUNK * 2 * sizeof(int16_t));

        size_t written;
        i2s_channel_write(s_tx, out, sizeof(out), &written, portMAX_DELAY);
        s_pos = (s_pos + CHUNK) % s_frames;
    }
}

int board_audio_pos(void)
{
    return s_pos;
}

static esp_err_t i2s_start(void)
{
    const i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    const i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_OUT_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_PIN_MCLK,
            .bclk = I2S_PIN_BCLK,
            .ws = I2S_PIN_LRC,
            .dout = I2S_PIN_DIN,
            .din = -1,
        },
    };

    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan, &s_tx, NULL), TAG, "kanal I2S");
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_tx, &std), TAG, "tryb I2S");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_tx), TAG, "start I2S");
#if SOUND_DRIVER == SOUND_ES8311
    ESP_RETURN_ON_ERROR(es8311_start(), TAG, "ES8311");     // zegar MCLK musi juz dzialac
#endif
    return ESP_OK;
}

int board_audio_start(int16_t *ring, int frames, int rate)
{
    if (rate != AUDIO_MIX_RATE || frames % CHUNK != 0) {
        return 0;
    }
    s_ring = ring;
    s_frames = frames;
    s_pos = 0;

    if (i2s_start() != ESP_OK) {
        return 0;
    }
    return xTaskCreatePinnedToCore(audio_task, "audio", 4096, NULL, 10, NULL, 0) == pdPASS;
}
