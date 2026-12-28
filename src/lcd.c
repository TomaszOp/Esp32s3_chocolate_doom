/**
 * @file
 * @brief Display: a task that converts frames and sends them through DMA (core 1). \n
 *        Ekran: zadanie, które przelicza klatki i wysyła je przez DMA (rdzeń 1).
 *
 * New display type: add its number and block of settings in config.h, its header below and its
 * driver in new_panel(). \n
 * Nowy typ ekranu: dodaj jego numer i blok ustawień w config.h, jego nagłówek poniżej, a sterownik
 * w new_panel().
 */

#include "lcd.h"

#include <string.h>
#include "config.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#if LCD_DRIVER == LCD_ILI9341
#include "esp_lcd_ili9341.h"
#elif LCD_DRIVER == LCD_ST7789
#include "esp_lcd_panel_st7789.h"
#endif

/// @brief Number of columns in the memory of the ILI9341 and ST7789. \n
/// Liczba kolumn w pamięci ILI9341 i ST7789.
#define MEMORY_COLUMNS  240

/// @brief Number of rows in the memory of the ILI9341 and ST7789. \n
/// Liczba wierszy w pamięci ILI9341 i ST7789.
#define MEMORY_ROWS     320

/// @brief Number of picture lines sent at a time. \n
/// Liczba linii obrazu wysyłanych naraz.
#define STRIPE_LINES    10

/// @brief Size of one stripe in bytes. \n
/// Rozmiar jednego paska w bajtach.
#define STRIPE_BYTES    (DISPLAY_WIDTH * STRIPE_LINES * sizeof(uint16_t))

/// @brief Name of this module in the log. \n
/// Nazwa tego modułu w logu.
static const char *TAG = "lcd";

/// @brief Display driver. \n
/// Sterownik ekranu.
static esp_lcd_panel_handle_t panel;

/// @brief Two stripe buffers for DMA (internal memory). \n
/// Dwa bufory pasków dla DMA (pamięć wewnętrzna).
static uint16_t *stripes[2];

/// @brief Counts the stripe buffers that are not being sent now. \n
/// Liczy bufory pasków, które nie są teraz wysyłane.
static SemaphoreHandle_t free_stripes;

/// @brief Frame sent by the task (PSRAM). \n
/// Klatka wysyłana przez zadanie (PSRAM).
static uint8_t *frame;

/// @brief Palette of the frame being sent. \n
/// Paleta wysyłanej klatki.
static uint16_t frame_palette[256];

/// @brief Palette for the next frame. \n
/// Paleta dla następnej klatki.
static uint16_t next_palette[256];

/// @brief Given when the task has finished sending the frame. \n
/// Oddawany, gdy zadanie skończy wysyłać klatkę.
static SemaphoreHandle_t frame_free;

/// @brief Task that sends frames. \n
/// Zadanie wysyłające klatki.
static TaskHandle_t display_task;

/**
 * @brief Called from an interrupt when a stripe has been sent. Releases its buffer. \n
 *        Wołana z przerwania po wysłaniu paska. Zwalnia jego bufor.
 *
 * @param[in] io   Not used. \n
 *                 Nieużywane.
 * @param[in] data Not used. \n
 *                 Nieużywane.
 * @param[in] ctx  Not used. \n
 *                 Nieużywane.
 * @return         true when a higher priority task has been woken up. \n
 *                 true, gdy obudzono zadanie o wyższym priorytecie.
 */
static bool on_transfer_done(esp_lcd_panel_io_handle_t io,
                             esp_lcd_panel_io_event_data_t *data, void *ctx)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(free_stripes, &woken);
    return woken == pdTRUE;
}

/**
 * @brief Waits until both stripe buffers have been sent. \n
 *        Czeka, aż oba bufory pasków zostaną wysłane.
 */
static void wait_all_sent(void)
{
    xSemaphoreTake(free_stripes, portMAX_DELAY);
    xSemaphoreTake(free_stripes, portMAX_DELAY);
    xSemaphoreGive(free_stripes);
    xSemaphoreGive(free_stripes);
}

/**
 * @brief Fills the whole display with black. \n
 *        Wypełnia cały ekran czernią.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
static esp_err_t clear_screen(void)
{
    esp_err_t err = ESP_OK;

    memset(stripes[0], 0, STRIPE_BYTES);
    for (int y = 0; y < DISPLAY_HEIGHT && err == ESP_OK; y += STRIPE_LINES) {
        int end = y + STRIPE_LINES < DISPLAY_HEIGHT ? y + STRIPE_LINES : DISPLAY_HEIGHT;
        xSemaphoreTake(free_stripes, portMAX_DELAY);
        err = esp_lcd_panel_draw_bitmap(panel, 0, y, DISPLAY_WIDTH, end, stripes[0]);
        if (err != ESP_OK) {
            xSemaphoreGive(free_stripes);
        }
    }
    wait_all_sent();
    return err;
}

#if LCD_SCALING
/**
 * @brief Scales a picture to LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT and sends it to the middle of the
 *        display. \n
 *        Skaluje obraz do LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT i wysyła go na środek ekranu.
 *
 * The game picture (320x200) and the menu picture (320x240) take the same place on the display. \n
 * Obraz gry (320x200) i obraz menu (320x240) zajmują na ekranie to samo miejsce.
 *
 * Exactly one of indexed and colors is given, the other one is NULL. \n
 * Podaje się tylko jeden z parametrów indexed i colors, drugi ma wartość NULL.
 *
 * @param[in] indexed      Picture with 8 bits per pixel, in the colors of frame_palette. \n
 *                         Obraz z 8 bitami na piksel, w kolorach z frame_palette.
 * @param[in] colors       Picture with colors from lcd_color(). \n
 *                         Obraz z kolorami z lcd_color().
 * @param[in] height       Picture height, the width is always SCREEN_WIDTH. \n
 *                         Wysokość obrazu, szerokość to zawsze SCREEN_WIDTH.
 * @param[in] first        First picture line to send. \n
 *                         Pierwsza wysyłana linia obrazu.
 * @param[in] count        Number of picture lines to send. \n
 *                         Liczba wysyłanych linii obrazu.
 */
static void send_scaled(const uint8_t *indexed, const uint16_t *colors, int height, int first, int count)
{
    const int left = (DISPLAY_WIDTH - LCD_PICTURE_WIDTH) / 2;
    const int top = (DISPLAY_HEIGHT - LCD_PICTURE_HEIGHT) / 2;
    // Linia y ekranu pokazuje linie y * height / LCD_PICTURE_HEIGHT obrazu, stad zaokraglenie w gore.
    const int begin = (first * LCD_PICTURE_HEIGHT + height - 1) / height;
    const int end = ((first + count) * LCD_PICTURE_HEIGHT + height - 1) / height;

    for (int y = begin, stripe = 0; y < end; y += STRIPE_LINES, stripe ^= 1) {
        const int lines = end - y < STRIPE_LINES ? end - y : STRIPE_LINES;
        int previous = -1;

        xSemaphoreTake(free_stripes, portMAX_DELAY);
        uint16_t *out = stripes[stripe];
        for (int i = 0; i < lines; i++, out += LCD_PICTURE_WIDTH) {
            const int line = (y + i) * height / LCD_PICTURE_HEIGHT;
            if (line == previous) {
                memcpy(out, out - LCD_PICTURE_WIDTH, LCD_PICTURE_WIDTH * sizeof(*out));
            } else if (indexed) {
                const uint8_t *in = indexed + line * SCREEN_WIDTH;
                for (int x = 0; x < LCD_PICTURE_WIDTH; x++) {
                    out[x] = frame_palette[in[x * SCREEN_WIDTH / LCD_PICTURE_WIDTH]];
                }
            } else {
                const uint16_t *in = colors + line * SCREEN_WIDTH;
                for (int x = 0; x < LCD_PICTURE_WIDTH; x++) {
                    out[x] = in[x * SCREEN_WIDTH / LCD_PICTURE_WIDTH];
                }
            }
            previous = line;
        }
        if (esp_lcd_panel_draw_bitmap(panel, left, top + y, left + LCD_PICTURE_WIDTH, top + y + lines,
                                      stripes[stripe]) != ESP_OK) {
            xSemaphoreGive(free_stripes);
        }
    }
    wait_all_sent();
}
#endif

/**
 * @brief Converts the frame to RGB565 and sends it stripe by stripe. \n
 *        Przelicza klatkę na RGB565 i wysyła ją pasek po pasku.
 */
static void send_frame(void)
{
#if LCD_SCALING
    send_scaled(frame, NULL, GAME_HEIGHT, 0, GAME_HEIGHT);
#else
    const int top = (DISPLAY_HEIGHT - GAME_HEIGHT) / 2;
    const uint8_t *pixels = frame;

    // Dwa bufory na zmiane: jeden jest wysylany przez DMA, drugi wypelniany.
    for (int y = 0; y < GAME_HEIGHT; y += STRIPE_LINES) {
        xSemaphoreTake(free_stripes, portMAX_DELAY);
        uint16_t *out = stripes[(y / STRIPE_LINES) & 1];
        for (int i = 0; i < GAME_WIDTH * STRIPE_LINES; i++) {
            out[i] = frame_palette[*pixels++];
        }
        if (esp_lcd_panel_draw_bitmap(panel, 0, top + y, DISPLAY_WIDTH, top + y + STRIPE_LINES, out) != ESP_OK) {
            xSemaphoreGive(free_stripes);
        }
    }
    wait_all_sent();
#endif
}

/**
 * @brief Task that waits for a frame and sends it. \n
 *        Zadanie, które czeka na klatkę i ją wysyła.
 *
 * @param[in] arg Not used. \n
 *                Nieużywane.
 */
static void display_task_main(void *arg)
{
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        send_frame();
        xSemaphoreGive(frame_free);
    }
}

/**
 * @brief Creates the driver of the display chosen in config.h. \n
 *        Tworzy sterownik ekranu wybranego w config.h.
 *
 * @param[in] io  Connection with the display. \n
 *                Połączenie z ekranem.
 * @param[in] dev Reset pin and color format. \n
 *                Pin resetu i format kolorów.
 * @return        ESP_OK or an error code. \n
 *                ESP_OK albo kod błędu.
 */
static esp_err_t new_panel(esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *dev)
{
#if LCD_DRIVER == LCD_ILI9341
    return esp_lcd_new_panel_ili9341(io, dev, &panel);
#elif LCD_DRIVER == LCD_ST7789
    return esp_lcd_new_panel_st7789(io, dev, &panel);
#endif
}

/**
 * @brief Sets the orientation of the picture from LCD_ROTATION and the settings of the display type. \n
 *        Ustawia położenie obrazu z LCD_ROTATION i ustawień typu ekranu.
 *
 * @return ESP_OK or an error code. \n
 *         ESP_OK albo kod błędu.
 */
static esp_err_t set_rotation(void)
{
    const bool quarter = LCD_ROTATION == LCD_ROTATE_90 || LCD_ROTATION == LCD_ROTATE_270;
    const bool swap = LCD_SWAP_XY != quarter;
    // Obrot o 180 stopni odwraca kolumny i wiersze pamieci ekranu, a o 90 i 270 tylko jedno z nich.
    const bool flip_columns = LCD_ROTATION == LCD_ROTATE_180
                              || LCD_ROTATION == (LCD_SWAP_XY ? LCD_ROTATE_270 : LCD_ROTATE_90);
    const bool flip_rows = LCD_ROTATION == LCD_ROTATE_180
                           || LCD_ROTATION == (LCD_SWAP_XY ? LCD_ROTATE_90 : LCD_ROTATE_270);

    ESP_RETURN_ON_ERROR(esp_lcd_panel_swap_xy(panel, swap), TAG, "orientation");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_mirror(panel, LCD_MIRROR_X != flip_columns, LCD_MIRROR_Y != flip_rows),
                        TAG, "mirror");
#if LCD_SCALING
    // Po odwroceniu adresy licza sie od drugiego konca pamieci, a ekran moze byc od niej mniejszy.
    int column = LCD_SWAP_XY ? LCD_GAP_Y : LCD_GAP_X;
    int row = LCD_SWAP_XY ? LCD_GAP_X : LCD_GAP_Y;
    if (flip_columns) {
        column = MEMORY_COLUMNS - (LCD_SWAP_XY ? LCD_HEIGHT : LCD_WIDTH) - column;
    }
    if (flip_rows) {
        row = MEMORY_ROWS - (LCD_SWAP_XY ? LCD_WIDTH : LCD_HEIGHT) - row;
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(panel, swap ? row : column, swap ? column : row), TAG, "offset");
#endif
    return ESP_OK;
}

esp_err_t lcd_init(void)
{
    frame = heap_caps_malloc(GAME_WIDTH * GAME_HEIGHT, MALLOC_CAP_SPIRAM);
    frame_free = xSemaphoreCreateBinary();
    ESP_RETURN_ON_FALSE(frame && frame_free, ESP_ERR_NO_MEM, TAG, "frame buffer");
    xSemaphoreGive(frame_free);

    free_stripes = xSemaphoreCreateCounting(2, 2);
    ESP_RETURN_ON_FALSE(free_stripes, ESP_ERR_NO_MEM, TAG, "semaphore");
    for (int i = 0; i < 2; i++) {
        stripes[i] = heap_caps_malloc(STRIPE_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
        ESP_RETURN_ON_FALSE(stripes[i], ESP_ERR_NO_MEM, TAG, "DMA buffer");
    }

    if (LCD_PIN_BL >= 0) {
        const gpio_config_t bl = {
            .pin_bit_mask = 1ULL << (LCD_PIN_BL & 63),
            .mode = GPIO_MODE_OUTPUT,
        };
        ESP_RETURN_ON_ERROR(gpio_config(&bl), TAG, "backlight");
        gpio_set_level(LCD_PIN_BL, !LCD_BL_ON_LEVEL);
    }

    const spi_bus_config_t bus = {
        .sclk_io_num = LCD_PIN_SCLK,
        .mosi_io_num = LCD_PIN_MOSI,
        .miso_io_num = -1,
        .quadhd_io_num = -1,
        .quadwp_io_num = -1,
        .max_transfer_sz = STRIPE_BYTES,
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "SPI bus");

    esp_lcd_panel_io_handle_t io;
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = LCD_PIN_CS,
        .dc_gpio_num = LCD_PIN_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_SPI_HZ,
        .trans_queue_depth = 10,
        .on_color_trans_done = on_transfer_done,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &io), TAG, "panel IO");

    const esp_lcd_panel_dev_config_t dev = {
        .reset_gpio_num = LCD_PIN_RST,
        .rgb_ele_order = LCD_COLOR_BGR ? LCD_RGB_ELEMENT_ORDER_BGR : LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_RETURN_ON_ERROR(new_panel(io, &dev), TAG, "display driver");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "init");
    ESP_RETURN_ON_ERROR(set_rotation(), TAG, "rotation");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(panel, LCD_INVERT_COLORS), TAG, "color inversion");
    ESP_RETURN_ON_ERROR(clear_screen(), TAG, "clear screen");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(panel, true), TAG, "display on");

    if (LCD_PIN_BL >= 0) {
        gpio_set_level(LCD_PIN_BL, LCD_BL_ON_LEVEL);
    }
    ESP_RETURN_ON_FALSE(xTaskCreatePinnedToCore(display_task_main, "display", 4096, NULL, 5, &display_task, 1) == pdPASS,
                        ESP_ERR_NO_MEM, TAG, "display task");
    return ESP_OK;
}

void lcd_set_palette(const uint8_t *rgb)
{
    for (int i = 0; i < 256; i++, rgb += 3) {
        next_palette[i] = lcd_color(rgb[0], rgb[1], rgb[2]);
    }
}

void lcd_show(const uint8_t *pixels)
{
    xSemaphoreTake(frame_free, portMAX_DELAY);
    memcpy(frame, pixels, GAME_WIDTH * GAME_HEIGHT);
    memcpy(frame_palette, next_palette, sizeof(frame_palette));
    xTaskNotifyGive(display_task);
}

void lcd_wait(void)
{
    xSemaphoreTake(frame_free, portMAX_DELAY);
    xSemaphoreGive(frame_free);
}

void lcd_show_lines(const uint16_t *pixels, int top, int height)
{
    xSemaphoreTake(frame_free, portMAX_DELAY);
#if LCD_SCALING
    send_scaled(NULL, pixels, SCREEN_HEIGHT, top, height);
#else
    for (int y = top; y < top + height; y += STRIPE_LINES) {
        xSemaphoreTake(free_stripes, portMAX_DELAY);
        uint16_t *out = stripes[(y / STRIPE_LINES) & 1];
        memcpy(out, pixels + y * DISPLAY_WIDTH, STRIPE_BYTES);
        if (esp_lcd_panel_draw_bitmap(panel, 0, y, DISPLAY_WIDTH, y + STRIPE_LINES, out) != ESP_OK) {
            xSemaphoreGive(free_stripes);
        }
    }
    wait_all_sent();
#endif
    xSemaphoreGive(frame_free);
}

void lcd_show_screen(const uint16_t *pixels)
{
    xSemaphoreTake(frame_free, portMAX_DELAY);
    for (int y = 0; y < DISPLAY_HEIGHT; y += STRIPE_LINES) {
        const int lines = DISPLAY_HEIGHT - y < STRIPE_LINES ? DISPLAY_HEIGHT - y : STRIPE_LINES;
        xSemaphoreTake(free_stripes, portMAX_DELAY);
        uint16_t *out = stripes[(y / STRIPE_LINES) & 1];
        memcpy(out, pixels + y * DISPLAY_WIDTH, lines * DISPLAY_WIDTH * sizeof(*out));
        if (esp_lcd_panel_draw_bitmap(panel, 0, y, DISPLAY_WIDTH, y + lines, out) != ESP_OK) {
            xSemaphoreGive(free_stripes);
        }
    }
    wait_all_sent();
    xSemaphoreGive(frame_free);
}
