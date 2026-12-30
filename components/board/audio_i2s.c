/**
 * @file audio_i2s.c
 * @brief EN: Sound output through I2S: an external DAC, amplifier or the ES8311 codec.
 *        PL: Wyjście dźwięku przez I2S: zewnętrzny DAC, wzmacniacz albo kodek ES8311.
 *
 * EN: The Quake mixer expects a sound card with DMA that plays a buffer in a loop. The task here acts as
 *     such a card: it reads the ring buffer, raises the rate to 44.1 kHz (many DACs do not accept 11025
 *     Hz) and sends the samples to I2S.
 * PL: Mikser Quake'a zakłada kartę dźwiękową z DMA, która w kółko odtwarza bufor. Zadanie w tym pliku ją
 *     udaje: czyta bufor pierścieniowy, podnosi częstotliwość do 44,1 kHz (wiele DAC-ów nie przyjmuje
 *     11025 Hz) i wysyła próbki do I2S.
 */

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_log.h"

#include "board.h"
#include "config.h"
#include "es8311.h"

/** EN: Mixer frames sent in one portion. A frame is one left and one right sample.
 *  PL: Liczba ramek miksera w jednej porcji. Ramka to jedna próbka lewa i jedna prawa. */
#define CHUNK       64
/** EN: How many output frames are made from one mixer frame.
 *  PL: Ile ramek wyjściowych powstaje z jednej ramki miksera. */
#define UPSAMPLE    (AUDIO_OUT_RATE / AUDIO_MIX_RATE)

_Static_assert(AUDIO_OUT_RATE % AUDIO_MIX_RATE == 0,
               "AUDIO_OUT_RATE musi byc wielokrotnoscia AUDIO_MIX_RATE");

/** EN: Name shown in the log messages of this file.
 *  PL: Nazwa widoczna w komunikatach tego pliku. */
static const char *TAG = "audio";

/** EN: I2S output channel.
 *  PL: Kanał wyjściowy I2S. */
static i2s_chan_handle_t s_tx;
/** EN: Ring buffer filled by the mixer: 16-bit stereo.
 *  PL: Bufor pierścieniowy wypełniany przez mikser: 16 bitów, stereo. */
static int16_t *s_ring;
/** EN: Length of the ring buffer in frames.
 *  PL: Długość bufora pierścieniowego w ramkach. */
static int s_frames;
/** EN: Frame of the ring buffer to be played next.
 *  PL: Ramka bufora, która będzie odtwarzana jako następna. */
static volatile int s_pos;

/**
 * @brief EN: Task on core 0 that plays the ring buffer in a loop.
 *        PL: Zadanie na rdzeniu 0, które w kółko odtwarza bufor pierścieniowy.
 *
 * @param arg EN: Not used.
 *            PL: Nieużywany.
 */
static void audio_task(void *arg)
{
    /** EN: Portion of samples for I2S after raising the rate.
     *  PL: Porcja próbek dla I2S po podniesieniu częstotliwości. */
    static int16_t out[CHUNK * UPSAMPLE * 2];
    int prev_l = 0, prev_r = 0;     // EN: last samples of both channels PL: ostatnie próbki obu kanałów

    (void)arg;
    for (;;) {
        int16_t *in = s_ring + s_pos * 2;
        int16_t *o = out;

        for (int i = 0; i < CHUNK; i++) {
            const int l = in[i * 2], r = in[i * 2 + 1];

            for (int k = 1; k <= UPSAMPLE; k++) {   // EN: linear interpolation PL: interpolacja liniowa
                *o++ = prev_l + (l - prev_l) * k / UPSAMPLE;
                *o++ = prev_r + (r - prev_r) * k / UPSAMPLE;
            }
            prev_l = l;
            prev_r = r;
        }
        // EN: Silence after playing: the sound does not repeat while the game is loading a level.
        // PL: Cisza po odtworzeniu: gdy gra wczytuje poziom, dźwięk się nie zapętla.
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

/**
 * @brief EN: Opens the I2S channel, starts it and configures the codec if the board has one.
 *        PL: Otwiera kanał I2S, uruchamia go i konfiguruje kodek, jeśli płytka go ma.
 *
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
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
    ESP_RETURN_ON_ERROR(es8311_start(), TAG, "ES8311");     // EN: MCLK must already be running PL: zegar MCLK musi już działać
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
