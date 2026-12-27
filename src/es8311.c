/**
 * @file
 * @brief ES8311 sound codec, used only for playback. Compiled only when SOUND_DRIVER is SOUND_ES8311. \n
 *        Kodek dźwięku ES8311, używany tylko do odtwarzania. Kompilowany tylko, gdy SOUND_DRIVER to
 *        SOUND_ES8311.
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

/// @brief I2C address of the codec. \n
/// Adres I2C kodeka.
#define ES8311_ADDRESS  0x18

/// @brief I2C clock frequency in Hz. \n
/// Częstotliwość zegara I2C w Hz.
#define ES8311_I2C_HZ   100000

/// @brief Longest time of one I2C transfer, in milliseconds. \n
/// Najdłuższy czas jednej transmisji I2C, w milisekundach.
#define ES8311_I2C_MS   100

/// @brief Reset register. \n
/// Rejestr resetu.
#define REG_RESET       0x00

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "es8311";

/// @brief Registers written after the reset, in this order: number, value. The values are the same as in
/// the Espressif es8311 driver for MCLK = 256 x the sampling rate. \n
/// Rejestry zapisywane po resecie, w tej kolejności: numer, wartość. Wartości są takie same jak w
/// sterowniku es8311 firmy Espressif dla MCLK = 256 x częstotliwość próbkowania.
static const uint8_t settings[][2] = {
    { 0x01, 0x3F },     // wszystkie zegary wlaczone, zrodlo: pin MCLK
    { 0x02, 0x00 },     // MCLK bez dzielenia i mnozenia
    { 0x03, 0x10 },     // nadprobkowanie ADC
    { 0x04, 0x10 },     // nadprobkowanie DAC
    { 0x05, 0x00 },     // zegary ADC i DAC bez dzielenia
    { 0x06, 0x03 },     // dzielnik BCLK
    { 0x07, 0x00 },     // dzielnik LRCK, starsze bity
    { 0x08, 0xFF },     // dzielnik LRCK: 256
    { 0x09, 0x0C },     // wejscie: I2S, 16 bitow, lewy kanal
    { 0x0A, 0x0C },     // wyjscie: I2S, 16 bitow
    { 0x0D, 0x01 },     // zasilanie czesci analogowej
    { 0x0E, 0x02 },     // wzmacniacz analogowy
    { 0x12, 0x00 },     // zasilanie DAC
    { 0x13, 0x10 },     // wyjscie analogowe
    { 0x1C, 0x6A },     // bez korektora ADC
    { 0x37, 0x08 },     // bez korektora DAC
    { 0x32, 0xBF },     // glosnosc 0 dB, reguluje ja SOUND_VOLUME
};

/**
 * @brief Writes one register of the codec. \n
 *        Zapisuje jeden rejestr kodeka.
 *
 * @param[in] device Codec on the I2C bus. \n
 *                   Kodek na magistrali I2C.
 * @param[in] reg    Register number. \n
 *                   Numer rejestru.
 * @param[in] value  New value. \n
 *                   Nowa wartość.
 * @return           ESP_OK or an error code. \n
 *                   ESP_OK albo kod błędu.
 */
static esp_err_t write_reg(i2c_master_dev_handle_t device, uint8_t reg, uint8_t value)
{
    const uint8_t data[] = { reg, value };

    return i2c_master_transmit(device, data, sizeof(data), ES8311_I2C_MS);
}

/**
 * @brief Resets the codec and writes all its settings. \n
 *        Resetuje kodek i zapisuje wszystkie jego ustawienia.
 *
 * @param[in] device Codec on the I2C bus. \n
 *                   Kodek na magistrali I2C.
 * @return           ESP_OK or an error code. \n
 *                   ESP_OK albo kod błędu.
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
    // Kodek pamieta ustawienia, wiec I2C nie jest juz potrzebne i zwalnia pamiec wewnetrzna.
    i2c_del_master_bus(bus);
    ESP_RETURN_ON_ERROR(err, TAG, "I2C");

    // Wzmacniacz na koncu, zeby nie bylo slychac trzasku przy starcie kodeka.
    vTaskDelay(pdMS_TO_TICKS(50));
    return gpio_set_level(SOUND_PIN_AMP, 1);
}

#endif
