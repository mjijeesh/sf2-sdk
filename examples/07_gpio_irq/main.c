#include "bsp.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SW1_GPIO    MSS_GPIO_8
#define SW2_GPIO    MSS_GPIO_9

static volatile bool     g_sw1_pressed = false;
static volatile bool     g_sw2_pressed = false;
static volatile uint32_t g_sw1_count   = 0u;
static volatile uint32_t g_sw2_count   = 0u;

static void delay_cycles(volatile uint32_t count)
{
    while (count--) {
        __NOP();
    }
}

static void uart_puts(mss_uart_instance_t *uart, const char *s)
{
    MSS_UART_polled_tx(uart, (const uint8_t *)s, (uint32_t)strlen(s));
}

/* Overrides weak vector in startup_m2sxxx.S for MSS_GPIO_8 */
void GPIO8_IRQHandler(void)
{
    MSS_GPIO_disable_irq(SW1_GPIO);
    MSS_GPIO_clear_irq(SW1_GPIO);
    g_sw1_count++;
    g_sw1_pressed = true;
}

/* Overrides weak vector in startup_m2sxxx.S for MSS_GPIO_9 */
void GPIO9_IRQHandler(void)
{
    MSS_GPIO_disable_irq(SW2_GPIO);
    MSS_GPIO_clear_irq(SW2_GPIO);
    g_sw2_count++;
    g_sw2_pressed = true;
}

int main(void)
{
    bsp_init();
    mss_uart_instance_t *uart = bsp_get_debug_uart();

    /*
     * Configure GPIO8 and GPIO9 as inputs with falling-edge interrupts
     * (active-low switches). Change to MSS_GPIO_IRQ_EDGE_POSITIVE if your
     * switches are active-high.
     */
    MSS_GPIO_config(SW1_GPIO, MSS_GPIO_INPUT_MODE | MSS_GPIO_IRQ_EDGE_NEGATIVE);
    MSS_GPIO_config(SW2_GPIO, MSS_GPIO_INPUT_MODE | MSS_GPIO_IRQ_EDGE_NEGATIVE);

    /* Clear any spurious pending interrupts before enabling */
    MSS_GPIO_clear_irq(SW1_GPIO);
    MSS_GPIO_clear_irq(SW2_GPIO);

    /* Enable GPIO interrupts (also enables GPIO8_IRQn / GPIO9_IRQn in NVIC) */
    MSS_GPIO_enable_irq(SW1_GPIO);
    MSS_GPIO_enable_irq(SW2_GPIO);

    uart_puts(uart, "\r\nSmartFusion2 GPIO External Interrupt Example\r\n");
    uart_puts(uart, "  SW1 (GPIO8): Turn LED0 ON\r\n");
    uart_puts(uart, "  SW2 (GPIO9): Turn LED0 OFF\r\n");

    char msg[64];

    while (1) {
        if (g_sw1_pressed) {
            g_sw1_pressed = false;
            bsp_led_set(0, 1u);

            snprintf(msg, sizeof(msg), "SW1 (GPIO8) pressed! Count = %lu\r\n",
                     (unsigned long)g_sw1_count);
            uart_puts(uart, msg);

            /* Simple debounce before re-enabling IRQ */
            delay_cycles(300000u);
            MSS_GPIO_clear_irq(SW1_GPIO);
            MSS_GPIO_enable_irq(SW1_GPIO);
        }

        if (g_sw2_pressed) {
            g_sw2_pressed = false;
            bsp_led_set(0, 0u);

            snprintf(msg, sizeof(msg), "SW2 (GPIO9) pressed! Count = %lu\r\n",
                     (unsigned long)g_sw2_count);
            uart_puts(uart, msg);

            /* Simple debounce before re-enabling IRQ */
            delay_cycles(300000u);
            MSS_GPIO_clear_irq(SW2_GPIO);
            MSS_GPIO_enable_irq(SW2_GPIO);
        }

        /* Sleep until the next GPIO interrupt arrives */
        __WFI();
    }

    return 0;
}