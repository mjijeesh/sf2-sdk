/**
  ******************************************************************************
  * @file    HX8347D.h
  * @brief   Waveshare 2.8" HX8347D 240x320 SPI TFT LCD Controller Driver.
  ******************************************************************************
  */

#ifndef _HX8347D_H_
#define _HX8347D_H_

#include "MacroAndConst.h"
#include <math.h>
#include <stdlib.h>

#define LCD_WIDTH    240
#define LCD_HEIGHT   320

#define FONT_1206    12
#define FONT_1608    16

#define WHITE          0xFFFF
#define BLACK          0x0000
#define BLUE           0x001F
#define BRED           0xF81F
#define GRED           0xFFE0
#define GBLUE          0x07FF
#define RED            0xF800
#define MAGENTA        0xF81F
#define GREEN          0x07E0
#define CYAN           0x7FFF
#define YELLOW         0xFFE0
#define BROWN          0xBC40
#define BRRED          0xFC07
#define GRAY           0x8430

#define LCD_CMD        0
#define LCD_DATA       1

void lcd_set_window(uint16_t hwX0, uint16_t hwY0, uint16_t hwX1, uint16_t hwY1);
void lcd_push_pixels(const uint8_t *pchRgb565Be, uint32_t wByteLen);

void lcd_clear_screen(uint16_t hwColor);
void lcd_init(void);
void lcd_draw_point(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwColor);
void lcd_display_char(uint16_t hwXpos, uint16_t hwYpos, uint8_t chChr, uint8_t chSize, uint16_t hwColor);
void lcd_display_num(uint16_t hwXpos, uint16_t hwYpos, uint32_t chNum, uint8_t chLen, uint8_t chSize, uint16_t hwColor);
void lcd_display_string(uint16_t hwXpos, uint16_t hwYpos, const uint8_t *pchString, uint8_t chSize, uint16_t hwColor);

void lcd_draw_circle(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwRadius, uint16_t hwColor);
void lcd_draw_rect(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwWidth, uint16_t hwHeight, uint16_t hwColor);
void lcd_draw_line(uint16_t hwXpos0, uint16_t hwYpos0, uint16_t hwXpos1, uint16_t hwYpos1, uint16_t hwColor);
void lcd_fill_rect(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwWidth, uint16_t hwHeight, uint16_t hwColor);
void lcd_draw_v_line(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwHeight, uint16_t hwColor);
void lcd_draw_h_line(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwWidth, uint16_t hwColor);

#endif /* _HX8347D_H_ */