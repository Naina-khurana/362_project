#include "tft.h"
#include "spi.h"
#include "pins.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "font.h"

void tft_command(uint8_t cmd)
{
    gpio_put(SD_CS, 1);
    gpio_put(PIN_DC, 0);
    gpio_put(PIN_CS, 0);

    spi_transfer(cmd);

    gpio_put(PIN_CS, 1);
}

void tft_data(uint8_t data)
{
    gpio_put(SD_CS, 1);
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_CS, 0);

    spi_transfer(data);

    gpio_put(PIN_CS, 1);
}

void tft_init(void)
{
    spi_bus_set_speed(4000000);

    gpio_init(PIN_DC);
    gpio_set_dir(PIN_DC, GPIO_OUT);

    gpio_init(PIN_nRESET);
    gpio_put(PIN_nRESET, 1);
    gpio_set_dir(PIN_nRESET, GPIO_OUT);

    // Hardware reset
    sleep_ms(10);
    gpio_put(PIN_nRESET, 0);
    sleep_ms(20);
    gpio_put(PIN_nRESET, 1);
    sleep_ms(150);

    // Software reset
    tft_command(0x01);
    sleep_ms(150);

    // Exit sleep mode
    tft_command(0x11);
    sleep_ms(120);

    // Memory access control
    tft_command(0x36);
    tft_data(0x48);

    // RGB565: 16 bits per pixel
    tft_command(0x3A);
    tft_data(0x55);

    // Normal display mode
    tft_command(0x13);

    // Display ON
    tft_command(0x29);
    sleep_ms(20);

    tft_fill_screen(TFT_BLACK);
}

void tft_set_window(
    uint16_t x0,
    uint16_t y0,
    uint16_t x1,
    uint16_t y1
)
{
    // Column address
    tft_command(0x2A);

    tft_data(x0 >> 8);
    tft_data(x0 & 0xFF);
    tft_data(x1 >> 8);
    tft_data(x1 & 0xFF);

    // Row address
    tft_command(0x2B);

    tft_data(y0 >> 8);
    tft_data(y0 & 0xFF);
    tft_data(y1 >> 8);
    tft_data(y1 & 0xFF);

    // Memory write
    tft_command(0x2C);
}

void tft_fill_rect(
    uint16_t x,
    uint16_t y,
    uint16_t width,
    uint16_t height,
    uint16_t color
)
{
    if (x >= TFT_WIDTH || y >= TFT_HEIGHT)
        return;

    if (width == 0 || height == 0)
        return;

    if (width > TFT_WIDTH - x)
        width = TFT_WIDTH - x;

    if (height > TFT_HEIGHT - y)
        height = TFT_HEIGHT - y;

    spi_bus_set_speed(4000000);

    tft_set_window(
        x, y,
        x + width - 1,
        y + height - 1
    );

    uint8_t buffer[128];

    for (int i = 0; i < 128; i += 2)
    {
        buffer[i] = color >> 8;
        buffer[i + 1] = color & 0xFF;
    }

    uint32_t remaining = (uint32_t)width * height * 2;

    gpio_put(SD_CS, 1);
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_CS, 0);

    while (remaining > 0)
    {
        uint32_t chunk =
            remaining > sizeof(buffer)
            ? sizeof(buffer)
            : remaining;

        spi_write_blocking(spi0, buffer, chunk);

        remaining -= chunk;
    }

    gpio_put(PIN_CS, 1);
}

void tft_fill_screen(uint16_t color)
{
    tft_fill_rect(
        0, 0,
        TFT_WIDTH,
        TFT_HEIGHT,
        color
    );
}

void tft_draw_char(uint16_t x, uint16_t y,
                   char c, uint16_t color,
                   uint16_t bg, uint8_t size)
{
    if (size == 0) return;

    // Convert lowercase to uppercase
    if (c >= 'a' && c <= 'z')
        c -= 32;

    if (c < 32 || c > 126)
        c = '?';

    for (uint8_t col = 0; col < 6; col++)
    {
        uint8_t line = 0;

        if (col < 5)
            line = font5x7[c - 32][col];

        for (uint8_t row = 0; row < 8; row++)
        {
            uint16_t pixel_color =
                (line & (1 << row)) ? color : bg;

            tft_fill_rect(
                x + col * size,
                y + row * size,
                size,
                size,
                pixel_color
            );
        }
    }
}

void tft_draw_string(uint16_t x, uint16_t y,
                     const char *str,
                     uint16_t color,
                     uint16_t bg, uint8_t size)
{
    if (size == 0) return;

    uint16_t start_x = x;

    while (*str)
    {
        if (*str == '\n')
        {
            x = start_x;
            y += 8 * size;
            str++;
            continue;
        }

        if (x + 6 * size > TFT_WIDTH)
        {
            x = start_x;
            y += 8 * size;
        }

        if (y + 8 * size > TFT_HEIGHT)
            break;

        tft_draw_char(x, y, *str, color, bg, size);

        x += 6 * size;
        str++;
    }
}
