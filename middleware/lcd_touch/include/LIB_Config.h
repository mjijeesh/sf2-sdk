/**
 * @file LIB_Config.h
 * @brief Hardware abstraction bridge mapping Waveshare 2.8" HX8347D LCD + XPT2046 Touch
 *        to sf2-sdk BSP (board_config.h) with sensible Creative Board defaults.
 */
#ifndef _USE_LIB_CONFIG_H_
#define _USE_LIB_CONFIG_H_

#include "MacroAndConst.h"
#include "bsp.h"
#include "board_config.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "mss_gpio.h"
#include "mss_spi.h"
#include "delay.h"
#include "SPI.h"
#include "HX8347D.h"
#include "Fonts.h"
#include "XPT2046.h"
#include "Touch.h"

#ifndef BOARD_LCD_SPI_INSTANCE
#define BOARD_LCD_SPI_INSTANCE      (&g_mss_spi1)
#endif
#ifndef BOARD_LCD_SPI_SLAVE
#define BOARD_LCD_SPI_SLAVE         MSS_SPI_SLAVE_0
#endif
#ifndef BOARD_LCD_SPI_MODE
#define BOARD_LCD_SPI_MODE          MSS_SPI_MODE3
#endif
#ifndef BOARD_LCD_SPI_CLK_DIV
#define BOARD_LCD_SPI_CLK_DIV       4u
#endif

#ifndef BOARD_TOUCH_SPI_INSTANCE
#define BOARD_TOUCH_SPI_INSTANCE    BOARD_LCD_SPI_INSTANCE
#endif
#ifndef BOARD_TOUCH_SPI_SLAVE
#define BOARD_TOUCH_SPI_SLAVE       MSS_SPI_SLAVE_1
#endif
#ifndef BOARD_TOUCH_SPI_MODE
#define BOARD_TOUCH_SPI_MODE        MSS_SPI_MODE3
#endif
#ifndef BOARD_TOUCH_SPI_CLK_DIV
#define BOARD_TOUCH_SPI_CLK_DIV     64u
#endif

#ifndef BOARD_SD_CS_GPIO
#define BOARD_SD_CS_GPIO            MSS_GPIO_2
#endif
#ifndef BOARD_TOUCH_CS_GPIO
#define BOARD_TOUCH_CS_GPIO         MSS_GPIO_3
#endif
#ifndef BOARD_LCD_CS_GPIO
#define BOARD_LCD_CS_GPIO           MSS_GPIO_4
#endif
#ifndef BOARD_LCD_BKL_GPIO
#define BOARD_LCD_BKL_GPIO          MSS_GPIO_5
#endif
#ifndef BOARD_LCD_DC_GPIO
#define BOARD_LCD_DC_GPIO           MSS_GPIO_6
#endif
#ifndef BOARD_TOUCH_IRQ_GPIO
#define BOARD_TOUCH_IRQ_GPIO        MSS_GPIO_7
#endif
#ifndef BOARD_TOUCH_IRQ_GPIO_MASK
#define BOARD_TOUCH_IRQ_GPIO_MASK   (1u << BOARD_TOUCH_IRQ_GPIO)
#endif

#define Bit_SET                     1u
#define Bit_RESET                   0u

#define LCD_SPI_INSTANCE            BOARD_LCD_SPI_INSTANCE
#define TP_SPI_INSTANCE             BOARD_TOUCH_SPI_INSTANCE

#define __LCD_BKL_SET()             (GPIO_BITBAND->GPIO_OUT[BOARD_LCD_BKL_GPIO] = 1u)
#define __LCD_BKL_CLR()             (GPIO_BITBAND->GPIO_OUT[BOARD_LCD_BKL_GPIO] = 0u)

#define __LCD_CS_SET()              (GPIO_BITBAND->GPIO_OUT[BOARD_LCD_CS_GPIO]  = 1u)
#define __LCD_CS_CLR()              (GPIO_BITBAND->GPIO_OUT[BOARD_LCD_CS_GPIO]  = 0u)

#define __LCD_DC_SET()              (GPIO_BITBAND->GPIO_OUT[BOARD_LCD_DC_GPIO]  = 1u)
#define __LCD_DC_CLR()              (GPIO_BITBAND->GPIO_OUT[BOARD_LCD_DC_GPIO]  = 0u)

#define __LCD_WRITE_BYTE(__D)           spi_write_byte(LCD_SPI_INSTANCE, (__D))
#define __LCD_WRITE_BUFFER(__P, __LEN)  spi_write_buffer(LCD_SPI_INSTANCE, (__P), (__LEN))
#define __LCD_WRITE_REPEAT(__C, __CNT)  spi_write_color_repeat(LCD_SPI_INSTANCE, (__C), (__CNT))

#define __XPT2046_CS_SET()          MSS_GPIO_set_output(BOARD_TOUCH_CS_GPIO, Bit_SET)
#define __XPT2046_CS_CLR()          MSS_GPIO_set_output(BOARD_TOUCH_CS_GPIO, Bit_RESET)
#define __XPT2046_IRQ_READ()        ((MSS_GPIO_get_inputs() & BOARD_TOUCH_IRQ_GPIO_MASK) != 0u)

#define __SD_CS_SET()               MSS_GPIO_set_output(BOARD_SD_CS_GPIO, Bit_SET)

void lcd_shield_bus_init(void);

#endif /* _USE_LIB_CONFIG_H_ */