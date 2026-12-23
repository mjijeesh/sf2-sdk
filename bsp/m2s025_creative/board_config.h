#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "mss_gpio.h"
#include "mss_spi.h"
#include "mss_uart.h"

#define BOARD_NAME                  "m2s025_creative_board"

/* On-board User LEDs (K16 = LED0, N16 = LED1) */
#define BOARD_LED0_GPIO             MSS_GPIO_0
#define BOARD_LED1_GPIO             MSS_GPIO_1
#define BOARD_LED_COUNT             2u

/*
 * On-board Switches:
 *   SW1 = DEVRST_N (Hardware Reset - not an MSS GPIO)
 *   SW2 = Pin H12 -> MSS_GPIO_8
 *   SW3 = Pin H13 -> MSS_GPIO_9
 */
#define BOARD_SW2_GPIO              MSS_GPIO_8
#define BOARD_SW3_GPIO              MSS_GPIO_9
#define BOARD_SW2_ID                0u
#define BOARD_SW3_ID                1u

/* Debug Console & On-board SPI0 Serial Flash */
#define BOARD_DEBUG_UART            (&g_mss_uart0)
#define BOARD_DEBUG_UART_BAUD       115200u
#define BOARD_USER_SPI              (&g_mss_spi0)
#define BOARD_FLASH_SPI             (&g_mss_spi0)
#define BOARD_FLASH_SPI_SLAVE       MSS_SPI_SLAVE_0

/* Arduino Header Waveshare 2.8" LCD (HX8347D) + Touch (XPT2046) Shield */
#define BOARD_LCD_SPI_INSTANCE      (&g_mss_spi1)
#define BOARD_LCD_SPI_SLAVE         MSS_SPI_SLAVE_0
#define BOARD_LCD_SPI_MODE          MSS_SPI_MODE3
#define BOARD_LCD_SPI_CLK_DIV       4u

#define BOARD_TOUCH_SPI_INSTANCE    BOARD_LCD_SPI_INSTANCE
#define BOARD_TOUCH_SPI_SLAVE       MSS_SPI_SLAVE_1
#define BOARD_TOUCH_SPI_MODE        MSS_SPI_MODE3
#define BOARD_TOUCH_SPI_CLK_DIV     64u

#define BOARD_SD_CS_GPIO            MSS_GPIO_2
#define BOARD_TOUCH_CS_GPIO         MSS_GPIO_3
#define BOARD_LCD_CS_GPIO           MSS_GPIO_4
#define BOARD_LCD_BKL_GPIO          MSS_GPIO_5
#define BOARD_LCD_DC_GPIO           MSS_GPIO_6
#define BOARD_TOUCH_IRQ_GPIO        MSS_GPIO_7
#define BOARD_TOUCH_IRQ_GPIO_MASK   (1u << BOARD_TOUCH_IRQ_GPIO)

#endif /* BOARD_CONFIG_H */