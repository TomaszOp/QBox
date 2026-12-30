/**
 * @file es8311.h
 * @brief EN: ES8311 sound codec, used only for playback.
 *        PL: Kodek dźwięku ES8311, używany tylko do odtwarzania.
 */

#pragma once

#include "esp_err.h"

/**
 * @brief EN: Configures the codec through I2C and turns on the speaker amplifier.
 *        PL: Konfiguruje kodek przez I2C i włącza wzmacniacz głośnika.
 *
 * EN: I2S must already be running, because the codec needs its clocks: 16-bit samples and MCLK equal to
 *     256 x the sampling rate.
 * PL: I2S musi już działać, bo kodek potrzebuje jego zegarów: próbki 16-bitowe i MCLK równy 256 x
 *     częstotliwość próbkowania.
 *
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
esp_err_t es8311_start(void);
