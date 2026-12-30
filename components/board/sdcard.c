/**
 * @file sdcard.c
 * @brief EN: SD card in the SDMMC mode (1 or 4 data lines) or on SPI, chosen with SD_USE_SDMMC in
 *            config.h.
 *        PL: Karta SD w trybie SDMMC (1 albo 4 linie danych) lub na SPI, do wyboru przez SD_USE_SDMMC w
 *            config.h.
 */

#include "driver/spi_common.h"
#include "driver/sdspi_host.h"
#include "driver/sdmmc_host.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

#include "board.h"
#include "config.h"
#include "board_priv.h"

// EN: A card with SD_PIN_D1 defined works on 4 data lines. A card with a damaged file system is never
//     formatted.
// PL: Gdy zdefiniowano SD_PIN_D1, karta pracuje na 4 liniach danych. Karta z uszkodzonym systemem plików
//     nigdy nie jest formatowana.
esp_err_t sdcard_init(void)
{
    sdmmc_card_t *card = NULL;
    const esp_vfs_fat_mount_config_t mount = {
        .format_if_mount_failed = false,
        .max_files = 8,
        .allocation_unit_size = 0,
    };
    esp_err_t err;

#if SD_USE_SDMMC
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SD_SPI_KHZ;

    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.clk = SD_PIN_SCLK;
    slot.cmd = SD_PIN_MOSI;
    slot.d0 = SD_PIN_MISO;
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
#ifdef SD_PIN_D1
    slot.width = 4;
    slot.d1 = SD_PIN_D1;
    slot.d2 = SD_PIN_D2;
    slot.d3 = SD_PIN_CS;
#else
    slot.width = 1;

    // EN: D3 must be high, otherwise the card switches to the SPI mode.
    // PL: D3 musi być w stanie wysokim, inaczej karta przejdzie w tryb SPI.
    gpio_reset_pin(SD_PIN_CS);
    gpio_set_direction(SD_PIN_CS, GPIO_MODE_OUTPUT);
    gpio_set_level(SD_PIN_CS, 1);
#endif

    err = esp_vfs_fat_sdmmc_mount(BOARD_SD_MOUNT, &host, &slot, &mount, &card);
#else
    const spi_bus_config_t bus = {
        .mosi_io_num = SD_PIN_MOSI,
        .miso_io_num = SD_PIN_MISO,
        .sclk_io_num = SD_PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 16 * 1024,
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO), "sd", "magistrala SPI");
    gpio_set_pull_mode(SD_PIN_MISO, GPIO_PULLUP_ONLY);

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI3_HOST;
    host.max_freq_khz = SD_SPI_KHZ;

    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = SPI3_HOST;
    slot.gpio_cs = SD_PIN_CS;

    err = esp_vfs_fat_sdspi_mount(BOARD_SD_MOUNT, &host, &slot, &mount, &card);
#endif

    if (err == ESP_OK) {
        sdmmc_card_print_info(stdout, card);
    }
    return err;
}
