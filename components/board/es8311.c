/**
 * @file es8311.c
 * @brief EN: ES8311 sound codec, used only for playback. Compiled only when SOUND_DRIVER is SOUND_ES8311.
 *        PL: Kodek dźwięku ES8311, używany tylko do odtwarzania. Kompilowany tylko, gdy SOUND_DRIVER to
 *            SOUND_ES8311.
 *
 * EN: The register values and the order of the start sequence come from the es8311 driver by Espressif Systems
 *     (github.com/espressif/esp-bsp, components/es8311), Apache License 2.0.
 * PL: Wartości rejestrów i kolejność uruchamiania pochodzą ze sterownika es8311 firmy Espressif Systems
 *     (github.com/espressif/esp-bsp, components/es8311), licencja Apache 2.0.
 */

#include "config.h"

#if SOUND_DRIVER == SOUND_ES8311

#include "es8311.h"

#include <stddef.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/** EN: I2C address of the codec.
 *  PL: Adres I2C kodeka. */
#define ES8311_ADDRESS  0x18

/** EN: I2C clock frequency in Hz.
 *  PL: Częstotliwość zegara I2C w Hz. */
#define ES8311_I2C_HZ   100000

/** EN: Longest time of one I2C transfer, in milliseconds.
 *  PL: Najdłuższy czas jednej transmisji I2C, w milisekundach. */
#define ES8311_I2C_MS   100

/** EN: Reset register.
 *  PL: Rejestr resetu. */
#define REG_RESET       0x00

/** EN: Name of this module in the log.
 *  PL: Nazwa tego modułu w logu. */
static const char *TAG = "es8311";

/** EN: Registers written after the reset, in this order: number, value. The values are the same as in the
 *      Espressif es8311 driver for MCLK = 256 x the sampling rate.
 *  PL: Rejestry zapisywane po resecie, w tej kolejności: numer, wartość. Wartości są takie same jak w
 *      sterowniku es8311 firmy Espressif dla MCLK = 256 x częstotliwość próbkowania. */
static const uint8_t settings[][2] = {
    { 0x01, 0x3F },     // EN: all clocks on, source: MCLK pin PL: wszystkie zegary włączone, źródło: pin MCLK
    { 0x02, 0x00 },     // EN: MCLK not divided or multiplied PL: MCLK bez dzielenia i mnożenia
    { 0x03, 0x10 },     // EN: ADC oversampling PL: nadpróbkowanie ADC
    { 0x04, 0x10 },     // EN: DAC oversampling PL: nadpróbkowanie DAC
    { 0x05, 0x00 },     // EN: ADC and DAC clocks not divided PL: zegary ADC i DAC bez dzielenia
    { 0x06, 0x03 },     // EN: BCLK divider PL: dzielnik BCLK
    { 0x07, 0x00 },     // EN: LRCK divider, high bits PL: dzielnik LRCK, starsze bity
    { 0x08, 0xFF },     // EN: LRCK divider: 256 PL: dzielnik LRCK: 256
    { 0x09, 0x0C },     // EN: input: I2S, 16 bits, left channel PL: wejście: I2S, 16 bitów, lewy kanał
    { 0x0A, 0x0C },     // EN: output: I2S, 16 bits PL: wyjście: I2S, 16 bitów
    { 0x0D, 0x01 },     // EN: power of the analog part PL: zasilanie części analogowej
    { 0x0E, 0x02 },     // EN: analog amplifier PL: wzmacniacz analogowy
    { 0x12, 0x00 },     // EN: DAC power PL: zasilanie DAC
    { 0x13, 0x10 },     // EN: analog output PL: wyjście analogowe
    { 0x1C, 0x6A },     // EN: no ADC equalizer PL: bez korektora ADC
    { 0x37, 0x08 },     // EN: no DAC equalizer PL: bez korektora DAC
    { 0x32, 0xBF },     // EN: volume 0 dB, SOUND_VOLUME controls it PL: głośność 0 dB, reguluje ją SOUND_VOLUME
};

/**
 * @brief EN: Writes one register of the codec.
 *        PL: Zapisuje jeden rejestr kodeka.
 *
 * @param device EN: Codec on the I2C bus.
 *               PL: Kodek na magistrali I2C.
 * @param reg    EN: Register number.
 *               PL: Numer rejestru.
 * @param value  EN: New value.
 *               PL: Nowa wartość.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
static esp_err_t write_reg(i2c_master_dev_handle_t device, uint8_t reg, uint8_t value)
{
    const uint8_t data[] = { reg, value };

    return i2c_master_transmit(device, data, sizeof(data), ES8311_I2C_MS);
}

/**
 * @brief EN: Resets the codec and writes all its settings.
 *        PL: Resetuje kodek i zapisuje wszystkie jego ustawienia.
 *
 * @param device EN: Codec on the I2C bus.
 *               PL: Kodek na magistrali I2C.
 * @return EN: ESP_OK or an error code.
 *         PL: ESP_OK albo kod błędu.
 */
static esp_err_t configure(i2c_master_dev_handle_t device)
{
    ESP_RETURN_ON_ERROR(write_reg(device, REG_RESET, 0x1F), TAG, "codec does not answer");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(write_reg(device, REG_RESET, 0x00), TAG, "reset");
    ESP_RETURN_ON_ERROR(write_reg(device, REG_RESET, 0x80), TAG, "power on");
    for (size_t i = 0; i < sizeof(settings) / sizeof(settings[0]); i++) {
        ESP_RETURN_ON_ERROR(write_reg(device, settings[i][0], settings[i][1]), TAG, "settings");
    }
    return ESP_OK;
}

// EN: Order: amplifier off, I2C, codec settings, amplifier on.
// PL: Kolejność: wyłączony wzmacniacz, I2C, ustawienia kodeka, włączony wzmacniacz.
esp_err_t es8311_start(void)
{
    const gpio_config_t amp = {
        .pin_bit_mask = 1ULL << SOUND_PIN_AMP,
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_set_level(SOUND_PIN_AMP, 0);
    ESP_RETURN_ON_ERROR(gpio_config(&amp), TAG, "amplifier pin");

    const i2c_master_bus_config_t bus_config = {
        .i2c_port = -1,
        .sda_io_num = I2C_PIN_SDA,
        .scl_io_num = I2C_PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_config, &bus), TAG, "I2C bus");

    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = ES8311_ADDRESS,
        .scl_speed_hz = ES8311_I2C_HZ,
    };
    i2c_master_dev_handle_t device;
    esp_err_t err = i2c_master_bus_add_device(bus, &device_config, &device);
    if (err == ESP_OK) {
        err = configure(device);
        i2c_master_bus_rm_device(device);
    }
    // EN: The codec remembers its settings, so I2C is no longer needed and its internal memory is freed.
    // PL: Kodek pamięta ustawienia, więc I2C nie jest już potrzebne i zwalnia pamięć wewnętrzną.
    i2c_del_master_bus(bus);
    ESP_RETURN_ON_ERROR(err, TAG, "I2C");

    // EN: The amplifier comes last, so that the click of the starting codec is not heard.
    // PL: Wzmacniacz na końcu, żeby nie było słychać trzasku przy starcie kodeka.
    vTaskDelay(pdMS_TO_TICKS(50));
    return gpio_set_level(SOUND_PIN_AMP, 1);
}

#endif
