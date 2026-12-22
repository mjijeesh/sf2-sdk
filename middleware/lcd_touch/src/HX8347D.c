/**
  ******************************************************************************
  * @file    LCD.c
  * @brief   Waveshare 2.8" HX8347D SPI LCD driver with hardware GRAM windowing
  *          and bulk FIFO streaming for SmartFusion2 MSS SPI.
  ******************************************************************************
  */

#include "LIB_Config.h"
#include "Fonts.h"
#include "HX8347D.h"

static void lcd_write_byte(uint8_t chByte, uint8_t chCmd)
{
    if (chCmd) {
        __LCD_DC_SET();
    } else {
        __LCD_DC_CLR();
    }

    __LCD_CS_CLR();
    __LCD_WRITE_BYTE(chByte);
    __LCD_CS_SET();
}

static void lcd_write_word(uint16_t hwData)
{
    uint8_t buf[2] = { (uint8_t)(hwData >> 8), (uint8_t)(hwData & 0xFFu) };
    __LCD_DC_SET();
    __LCD_CS_CLR();
    __LCD_WRITE_BUFFER(buf, 2u);
    __LCD_CS_SET();
}

static void lcd_write_register(uint8_t chRegister, uint8_t chValue)
{
    lcd_write_byte(chRegister, LCD_CMD);
    lcd_write_byte(chValue, LCD_DATA);
}

/* Set active HX8347D GRAM window [hwX0..hwX1, hwY0..hwY1] */
void lcd_set_window(uint16_t hwX0, uint16_t hwY0, uint16_t hwX1, uint16_t hwY1)
{
    lcd_write_register(0x02, (uint8_t)(hwX0 >> 8));
    lcd_write_register(0x03, (uint8_t)(hwX0 & 0xFFu)); /* Column Start */
    lcd_write_register(0x04, (uint8_t)(hwX1 >> 8));
    lcd_write_register(0x05, (uint8_t)(hwX1 & 0xFFu)); /* Column End   */

    lcd_write_register(0x06, (uint8_t)(hwY0 >> 8));
    lcd_write_register(0x07, (uint8_t)(hwY0 & 0xFFu)); /* Row Start    */
    lcd_write_register(0x08, (uint8_t)(hwY1 >> 8));
    lcd_write_register(0x09, (uint8_t)(hwY1 & 0xFFu)); /* Row End      */
}

void lcd_push_pixels(const uint8_t *pchRgb565Be, uint32_t wByteLen)
{
    lcd_write_byte(0x22, LCD_CMD);
    __LCD_DC_SET();
    __LCD_CS_CLR();
    __LCD_WRITE_BUFFER(pchRgb565Be, wByteLen);
    __LCD_CS_SET();
}

void lcd_set_cursor(uint16_t hwXpos, uint16_t hwYpos)
{
    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT) {
        return;
    }
    lcd_set_window(hwXpos, hwYpos, hwXpos, hwYpos);
}

void lcd_fill_rect(uint16_t hwXpos, uint16_t hwYpos,
                   uint16_t hwWidth, uint16_t hwHeight, uint16_t hwColor)
{
    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT || hwWidth == 0u || hwHeight == 0u) {
        return;
    }

    uint16_t x1 = (hwXpos + hwWidth  > LCD_WIDTH)  ? (LCD_WIDTH  - 1u) : (hwXpos + hwWidth  - 1u);
    uint16_t y1 = (hwYpos + hwHeight > LCD_HEIGHT) ? (LCD_HEIGHT - 1u) : (hwYpos + hwHeight - 1u);
    uint32_t pixels = (uint32_t)(x1 - hwXpos + 1u) * (uint32_t)(y1 - hwYpos + 1u);

    lcd_set_window(hwXpos, hwYpos, x1, y1);
    lcd_write_byte(0x22, LCD_CMD);

    __LCD_DC_SET();
    __LCD_CS_CLR();
    __LCD_WRITE_REPEAT(hwColor, pixels);
    __LCD_CS_SET();
}

void lcd_clear_screen(uint16_t hwColor)
{
    lcd_fill_rect(0u, 0u, LCD_WIDTH, LCD_HEIGHT, hwColor);
}

void lcd_draw_point(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwColor)
{
    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT) {
        return;
    }

    lcd_set_cursor(hwXpos, hwYpos);
    lcd_write_byte(0x22, LCD_CMD);
    lcd_write_word(hwColor);
}

void lcd_display_char(uint16_t hwXpos, uint16_t hwYpos,
                      uint8_t chChr, uint8_t chSize, uint16_t hwColor)
{
    uint8_t i, j, chTemp = 0u;
    uint16_t hwYpos0 = hwYpos;

    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT || chChr < 0x20u) {
        return;
    }

    for (i = 0u; i < chSize; i++) {
        if (FONT_1206 == chSize) {
            chTemp = c_chFont1206[chChr - 0x20u][i];
        } else if (FONT_1608 == chSize) {
            chTemp = c_chFont1608[chChr - 0x20u][i];
        }

        for (j = 0u; j < 8u; j++) {
            if (chTemp & 0x80u) {
                lcd_draw_point(hwXpos, hwYpos, hwColor);
            }
            chTemp <<= 1;
            hwYpos++;
            if ((hwYpos - hwYpos0) == chSize) {
                hwYpos = hwYpos0;
                hwXpos++;
                break;
            }
        }
    }
}

static uint32_t _pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1u;
    while (n--) {
        result *= m;
    }
    return result;
}

void lcd_display_num(uint16_t hwXpos, uint16_t hwYpos,
                     uint32_t chNum, uint8_t chLen,
                     uint8_t chSize, uint16_t hwColor)
{
    uint8_t i, chTemp, chShow = 0u;

    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT) {
        return;
    }

    for (i = 0u; i < chLen; i++) {
        chTemp = (uint8_t)((chNum / _pow(10u, (uint8_t)(chLen - i - 1u))) % 10u);
        if (chShow == 0u && i < (chLen - 1u)) {
            if (chTemp == 0u) {
                lcd_display_char(hwXpos + (chSize / 2u) * i, hwYpos, ' ', chSize, hwColor);
                continue;
            } else {
                chShow = 1u;
            }
        }
        lcd_display_char(hwXpos + (chSize / 2u) * i, hwYpos, (uint8_t)(chTemp + '0'), chSize, hwColor);
    }
}

void lcd_display_string(uint16_t hwXpos, uint16_t hwYpos,
                        const uint8_t *pchString,
                        uint8_t chSize, uint16_t hwColor)
{
    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT) {
        return;
    }

    while (*pchString != '\0') {
        if (hwXpos > (LCD_WIDTH - chSize / 2u)) {
            hwXpos = 0u;
            hwYpos += chSize;
            if (hwYpos > (LCD_HEIGHT - chSize)) {
                hwYpos = hwXpos = 0u;
                lcd_clear_screen(0x0000u);
            }
        }

        lcd_display_char(hwXpos, hwYpos, *pchString, chSize, hwColor);
        hwXpos += chSize / 2u;
        pchString++;
    }
}

void lcd_draw_line(uint16_t hwXpos0, uint16_t hwYpos0,
                   uint16_t hwXpos1, uint16_t hwYpos1, uint16_t hwColor)
{
    int x = (int)hwXpos1 - (int)hwXpos0;
    int y = (int)hwYpos1 - (int)hwYpos0;
    int dx = abs(x), sx = hwXpos0 < hwXpos1 ? 1 : -1;
    int dy = -abs(y), sy = hwYpos0 < hwYpos1 ? 1 : -1;
    int err = dx + dy, e2;

    if (hwXpos0 >= LCD_WIDTH || hwYpos0 >= LCD_HEIGHT ||
        hwXpos1 >= LCD_WIDTH || hwYpos1 >= LCD_HEIGHT) {
        return;
    }

    for (;;) {
        lcd_draw_point(hwXpos0, hwYpos0, hwColor);
        e2 = 2 * err;
        if (e2 >= dy) {
            if (hwXpos0 == hwXpos1) break;
            err += dy;
            hwXpos0 = (uint16_t)((int)hwXpos0 + sx);
        }
        if (e2 <= dx) {
            if (hwYpos0 == hwYpos1) break;
            err += dx;
            hwYpos0 = (uint16_t)((int)hwYpos0 + sy);
        }
    }
}

void lcd_draw_circle(uint16_t hwXpos, uint16_t hwYpos,
                     uint16_t hwRadius, uint16_t hwColor)
{
    int x = -(int)hwRadius, y = 0, err = 2 - 2 * (int)hwRadius, e2;

    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT) {
        return;
    }

    do {
        lcd_draw_point((uint16_t)((int)hwXpos - x), (uint16_t)((int)hwYpos + y), hwColor);
        lcd_draw_point((uint16_t)((int)hwXpos + x), (uint16_t)((int)hwYpos + y), hwColor);
        lcd_draw_point((uint16_t)((int)hwXpos + x), (uint16_t)((int)hwYpos - y), hwColor);
        lcd_draw_point((uint16_t)((int)hwXpos - x), (uint16_t)((int)hwYpos - y), hwColor);
        e2 = err;
        if (e2 <= y) {
            err += ++y * 2 + 1;
            if (-x == y && e2 <= x) e2 = 0;
        }
        if (e2 > x) {
            err += ++x * 2 + 1;
        }
    } while (x <= 0);
}

void lcd_draw_v_line(uint16_t hwXpos, uint16_t hwYpos,
                     uint16_t hwHeight, uint16_t hwColor)
{
    lcd_fill_rect(hwXpos, hwYpos, 1u, hwHeight, hwColor);
}

void lcd_draw_h_line(uint16_t hwXpos, uint16_t hwYpos,
                     uint16_t hwWidth, uint16_t hwColor)
{
    lcd_fill_rect(hwXpos, hwYpos, hwWidth, 1u, hwColor);
}

void lcd_draw_rect(uint16_t hwXpos, uint16_t hwYpos,
                   uint16_t hwWidth, uint16_t hwHeight, uint16_t hwColor)
{
    if (hwXpos >= LCD_WIDTH || hwYpos >= LCD_HEIGHT) {
        return;
    }

    lcd_draw_h_line(hwXpos, hwYpos, hwWidth, hwColor);
    lcd_draw_h_line(hwXpos, hwYpos + hwHeight, hwWidth, hwColor);
    lcd_draw_v_line(hwXpos, hwYpos, hwHeight, hwColor);
    lcd_draw_v_line(hwXpos + hwWidth, hwYpos, hwHeight + 1u, hwColor);
}

void lcd_init(void)
{
    __LCD_CS_SET();
    __LCD_BKL_SET();

    /* Driving ability Setting */
    lcd_write_register(0xEA, 0x00);
    lcd_write_register(0xEB, 0x20);
    lcd_write_register(0xEC, 0x0C);
    lcd_write_register(0xED, 0xC4);
    lcd_write_register(0xE8, 0x38);
    lcd_write_register(0xE9, 0x10);
    lcd_write_register(0xF1, 0x01);
    lcd_write_register(0xF2, 0x10);

    /* Gamma 2.2 Setting */
    lcd_write_register(0x40, 0x01);
    lcd_write_register(0x41, 0x00);
    lcd_write_register(0x42, 0x00);
    lcd_write_register(0x43, 0x10);
    lcd_write_register(0x44, 0x0E);
    lcd_write_register(0x45, 0x24);
    lcd_write_register(0x46, 0x04);
    lcd_write_register(0x47, 0x50);
    lcd_write_register(0x48, 0x02);
    lcd_write_register(0x49, 0x13);
    lcd_write_register(0x4A, 0x19);
    lcd_write_register(0x4B, 0x19);
    lcd_write_register(0x4C, 0x16);
    lcd_write_register(0x50, 0x1B);
    lcd_write_register(0x51, 0x31);
    lcd_write_register(0x52, 0x2F);
    lcd_write_register(0x53, 0x3F);
    lcd_write_register(0x54, 0x3F);
    lcd_write_register(0x55, 0x3E);
    lcd_write_register(0x56, 0x2F);
    lcd_write_register(0x57, 0x7B);
    lcd_write_register(0x58, 0x09);
    lcd_write_register(0x59, 0x06);
    lcd_write_register(0x5A, 0x06);
    lcd_write_register(0x5B, 0x0C);
    lcd_write_register(0x5C, 0x1D);
    lcd_write_register(0x5D, 0xCC);

    /* Power Voltage Setting */
    lcd_write_register(0x1B, 0x1B);
    lcd_write_register(0x1A, 0x01);
    lcd_write_register(0x24, 0x2F);
    lcd_write_register(0x25, 0x57);
    lcd_write_register(0x23, 0x88);

    /* Power on Setting */
    lcd_write_register(0x18, 0x34);
    lcd_write_register(0x19, 0x01);
    lcd_write_register(0x01, 0x00);
    lcd_write_register(0x1F, 0x88);
    delay_ms(5);
    lcd_write_register(0x1F, 0x80);
    delay_ms(5);
    lcd_write_register(0x1F, 0x90);
    delay_ms(5);
    lcd_write_register(0x1F, 0xD0);
    delay_ms(5);

    /* 65k RGB565 color selection */
    lcd_write_register(0x17, 0x05);
    lcd_write_register(0x36, 0x00);

    /* Display ON Setting */
    lcd_write_register(0x28, 0x38);
    delay_ms(40);
    lcd_write_register(0x28, 0x3F);
    lcd_write_register(0x16, 0x18);

    lcd_set_window(0u, 0u, LCD_WIDTH - 1u, LCD_HEIGHT - 1u);
    lcd_clear_screen(WHITE);
}

void lcd_shield_bus_init(void)
{
    SYSREG->WDOG_CR = 0x00000000u;
    SystemCoreClockUpdate();
    delay_init(SystemCoreClock);

    /* Configure Shield GPIOs */
    MSS_GPIO_config(BOARD_LCD_CS_GPIO,    MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_LCD_DC_GPIO,    MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_LCD_BKL_GPIO,   MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_SD_CS_GPIO,     MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_TOUCH_CS_GPIO,  MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_TOUCH_IRQ_GPIO, MSS_GPIO_INPUT_MODE);

    MSS_GPIO_set_output(BOARD_LCD_CS_GPIO,   1u);
    MSS_GPIO_set_output(BOARD_SD_CS_GPIO,    1u);
    MSS_GPIO_set_output(BOARD_TOUCH_CS_GPIO, 1u);

    /* Initialize shared MSS SPI peripheral with separate clock profiles:
     *   SLAVE_0 -> Fast HX8347D LCD clock (e.g. /4 = 25 MHz @ 100 MHz PCLK1)
     *   SLAVE_1 -> Slow XPT2046 ADC clock (e.g. /64 = 1.56 MHz @ 100 MHz PCLK1)
     */
    MSS_SPI_init(BOARD_LCD_SPI_INSTANCE);
    MSS_SPI_configure_master_mode(
        BOARD_LCD_SPI_INSTANCE,
        BOARD_LCD_SPI_SLAVE,
        BOARD_LCD_SPI_MODE,
        BOARD_LCD_SPI_CLK_DIV,
        MSS_SPI_BLOCK_TRANSFER_FRAME_SIZE
    );

    if (BOARD_TOUCH_SPI_INSTANCE != BOARD_LCD_SPI_INSTANCE) {
        MSS_SPI_init(BOARD_TOUCH_SPI_INSTANCE);
    }
    MSS_SPI_configure_master_mode(
        BOARD_TOUCH_SPI_INSTANCE,
        BOARD_TOUCH_SPI_SLAVE,
        BOARD_TOUCH_SPI_MODE,
        BOARD_TOUCH_SPI_CLK_DIV,
        MSS_SPI_BLOCK_TRANSFER_FRAME_SIZE
    );

    /* Default active profile to LCD */
    MSS_SPI_set_slave_select(BOARD_LCD_SPI_INSTANCE, BOARD_LCD_SPI_SLAVE);
}
