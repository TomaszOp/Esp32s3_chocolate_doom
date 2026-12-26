/**
 * @file
 * @brief SD card connected through SPI. \n
 *        Karta SD podłączona przez SPI.
 */

#pragma once

#include "esp_err.h"

/**
 * @brief Mounts the SD card (FAT) at SD_MOUNT_POINT. Never formats the card. \n
 *        Montuje kartę SD (FAT) w SD_MOUNT_POINT. Nigdy nie formatuje karty.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
esp_err_t sdcard_mount(void);
