#ifndef TFT_H
#define TFT_H

#include <stdint.h>

#define TFT_WIDTH   240
#define TFT_HEIGHT  320

// RGB565 colors
#define TFT_BLACK   0x0000
#define TFT_WHITE   0xFFFF
#define TFT_RED     0xF800
#define TFT_GREEN   0x07E0
#define TFT_BLUE    0x001F
#define TFT_YELLOW  0xFFE0
#define TFT_CYAN    0x07FF

void tft_init(void);
void tft_command(uint8_t cmd);
void tft_data(uint8_t data);

void tft_set_window(
    uint16_t x0,
    uint16_t y0,
    uint16_t x1,
    uint16_t y1
);

void tft_fill_screen(uint16_t color);

void tft_fill_rect(
    uint16_t x,
    uint16_t y,
    uint16_t width,
    uint16_t height,
    uint16_t color
);

void tft_draw_char(
    uint16_t x, uint16_t y,
    char c,
    uint16_t color,
    uint16_t bg,
    uint8_t size
);

void tft_draw_string(
    uint16_t x, uint16_t y,
    const char *str,
    uint16_t color,
    uint16_t bg,
    uint8_t size
);

#endif
