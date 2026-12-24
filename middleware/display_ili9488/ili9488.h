#ifndef ILI9488_H
#define ILI9488_H

#include <stdint.h>

typedef enum {
    ILI9488_ROT_0 = 0,
    ILI9488_ROT_90,
    ILI9488_ROT_180,
    ILI9488_ROT_270
} ili9488_rotation_t;

int  ili9488_init(ili9488_rotation_t rot);
void ili9488_set_rotation(ili9488_rotation_t rot);
void ili9488_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ili9488_write_pixels_rgb565(const uint16_t *pixels, uint32_t count);
void ili9488_fill_rgb565(uint16_t color, uint32_t count);
void ili9488_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ili9488_backlight(uint8_t on);

#endif /* ILI9488_H */