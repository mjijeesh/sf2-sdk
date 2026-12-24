#ifndef SF2_AC320007_CONFIG_H
#define SF2_AC320007_CONFIG_H

#include <stdint.h>

/* Panel geometry (native 320x480 portrait) */
#define AC320007_LCD_WIDTH          320U
#define AC320007_LCD_HEIGHT         480U

#define AC320007_LCD_RST_GPIO       5U   /* MIKROBUS_LCD_RSTn -> GPIO_5_M2F (Pin R10) */
#define AC320007_LCD_DC_GPIO        6U   /* MIKROBUS_LCD_DC   -> GPIO_6_M2F (Pin R8)  */
#define AC320007_TOUCH_INT_GPIO     7U   /* MIKROBUS_TOUCH_INT-> GPIO_7_F2M (Pin T8)  */

/* maXTouch 7-bit I2C address (0x4A primary, 0x4B alternate) */
#define AC320007_TOUCH_I2C_ADDR     0x4AU

/*
 * Default touch coordinate transform from maXTouch sensor (480x320 landscape)
 * to ILI9488 ROT_0 (320x480 portrait, MADCTL = 0x48):
 *   Bit 0 (0x01): SWAP_XY  (1 = map horizontal 0..479 -> portrait Y, vertical 0..319 -> portrait X)
 *   Bit 1 (0x02): INVERT_X (1 = mirror portrait X: 319 - x)
 *   Bit 2 (0x04): INVERT_Y (1 = mirror portrait Y: 479 - y)
 *
 * Common AC320007 portrait orientations:
 *   0x03 (SWAP_XY | INVERT_X) : 90-deg CW  (touch X=0..479 -> top-to-bottom Y, Y=0..319 -> right-to-left X)
 *   0x05 (SWAP_XY | INVERT_Y) : 90-deg CCW (touch X=0..479 -> bottom-to-top Y, Y=0..319 -> left-to-right X)
 *
 * Note: Example 11 also includes a 2-tap on-screen "Align" button (and SW2/SW3 shortcut)
 * that auto-detects and applies the exact orientation mask at runtime!
 */
#ifndef AC320007_TOUCH_DEFAULT_ORIENT
#define AC320007_TOUCH_DEFAULT_ORIENT   0x03U
#endif

void    ac320007_hw_init(void);
void    ac320007_hw_cs_assert(uint8_t assert);
void    ac320007_hw_dc_set_data(uint8_t is_data);
void    ac320007_hw_rst_assert(uint8_t assert);
void    ac320007_hw_bl_set(uint8_t on);
int     ac320007_hw_spi_write(const uint8_t *data, uint32_t len);
int     ac320007_hw_i2c_write_read(uint8_t addr,
                                   const uint8_t *tx, uint32_t tx_len,
                                   uint8_t *rx, uint32_t rx_len);
void    ac320007_hw_delay_ms(uint32_t ms);
uint8_t ac320007_hw_touch_irq_asserted(void);

#endif /* SF2_AC320007_CONFIG_H */
