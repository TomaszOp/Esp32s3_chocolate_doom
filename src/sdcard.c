/**
 * @file
 * @brief Mounting of the SD card on the SPI3 bus. \n
 *        Montowanie karty SD na magistrali SPI3.
 */

#include "sdcard.h"

#include <stdio.h>
#include "config.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "sdcard";

esp_err_t sdcard_mount(void)
{
    const spi_bus_config_t bus = {
        .sclk_io_num = SD_PIN_SCLK,
        .mosi_io_num = SD_PIN_MOSI,
        .miso_io_num = SD_PIN_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 16 * 1024,
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "SPI bus");

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI3_HOST;
    host.max_freq_khz = SD_SPI_KHZ;

    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = SPI3_HOST;
    slot.gpio_cs = SD_PIN_CS;

    const esp_vfs_fat_mount_config_t mount = {
        .format_if_mount_failed = false,    // nigdy nie kasuj karty uzytkownika
        .max_files = 8,
    };
    sdmmc_card_t *card;
    esp_err_t err = esp_vfs_fat_sdspi_mount(SD_MOUNT_POINT, &host, &slot, &mount, &card);
    if (err != ESP_OK) {
        spi_bus_free(SPI3_HOST);
        return err;
    }
    sdmmc_card_print_info(stdout, card);
    return ESP_OK;
}
