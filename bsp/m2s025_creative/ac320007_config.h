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