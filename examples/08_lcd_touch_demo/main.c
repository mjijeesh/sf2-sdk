/**
 * @file main.c
 * @brief SmartFusion2 SDK - Waveshare 2.8" HX8347D SPI LCD & XPT2046 Touch Calibration Demo.
 */
#include "bsp.h"
#include "LIB_Config.h"
#include "lcd_test_suite.h"
#include <stdio.h>

static void uart_puts(const char *s)
{
    MSS_UART_polled_tx_string(bsp_get_debug_uart(), (const uint8_t *)s);
}

int main(void)
{
    /* Initialize standard sf2-sdk BSP (LED0, MMUART0 @ 115200) */
    bsp_init();

    /* Initialize LCD/Touch shield GPIOs, Timer1 delay, and dual-speed MSS SPI1 profiles */
    lcd_shield_bus_init();
    lcd_init();
    tp_init();

    uart_puts("\r\n**********************************************************************\r\n");
    uart_puts("************ SmartFusion2 SDK - SPI LCD & Touch Demo *****************\r\n");
    uart_puts("**********************************************************************\r\n");
    uart_puts(" Target Board : " BOARD_NAME "\r\n");

    /* Keep shared microSD CS deselected */
    __SD_CS_SET();

    /* 1. Run 5-stage LCD visual & SPI speed benchmark suite */
    lcd_run_diagnostics();


    /* Temporary XPT2046 4-channel diagnostic: tap left edge, then right edge */
    uart_puts("[DIAG] Touch LEFT edge then RIGHT edge (printing 8 samples)...\r\n");
    for (uint8_t s = 0u; s < 8u; ) {
        if (!(__XPT2046_IRQ_READ())) {
            uint16_t xd  = xpt2046_read_ad_value(0xD0u); /* Diff X  (drives X+ & X-) */
            uint16_t xse = xpt2046_read_ad_value(0xD4u); /* Single-ended X */
            uint16_t yd  = xpt2046_read_ad_value(0x90u); /* Diff Y  (drives Y+ & Y-) */
            uint16_t z1  = xpt2046_read_ad_value(0xB0u); /* Pressure Z1 (drives X- to GND, Y+ to VCC) */
            uint16_t z2  = xpt2046_read_ad_value(0xC0u); /* Pressure Z2 */
            char dmsg[96];
            snprintf(dmsg, sizeof(dmsg),
                     "[DIAG %u] X_diff=%4u X_se=%4u Y_diff=%4u Z1=%4u Z2=%4u\r\n",
                     (unsigned)s, xd, xse, yd, z1, z2);
            uart_puts(dmsg);
            delay_ms(400u);
            s++;
        }
    }
    

    /* 2. Run 4-point touch calibration and print resulting calibration matrix */
    tp_adjust();

    const tp_dev_t *cal = tp_get_dev();
    char buf[128];
    snprintf(buf, sizeof(buf),
             "[TOUCH CAL] swap_xy=%u | fXfac_x1000=%d iXoff=%d | fYfac_x1000=%d iYoff=%d\r\n",
             (unsigned)cal->chType,
             (int)(cal->fXfac * 1000.0f), (int)cal->iXoff,
             (int)(cal->fYfac * 1000.0f), (int)cal->iYoff);
    uart_puts(buf);

    /* 3. Launch interactive drawing canvas (with R/G/B/BLK swatches, CAL & CLR) */
    tp_dialog();

    while (1) {
        tp_draw_board();
    }

    return 0;
}