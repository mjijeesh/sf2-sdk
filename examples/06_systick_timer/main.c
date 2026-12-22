#include "bsp.h"
#include "system_m2sxxx.h"

#include <stdint.h>
#include <stdio.h>

/* Millisecond tick counter incremented in SysTick_Handler */
static volatile uint32_t g_systick_ms = 0u;

/* Cortex-M3 SysTick Interrupt Handler (overrides weak vector in startup_m2sxxx.S) */
void SysTick_Handler(void)
{
    g_systick_ms++;
}

static uint32_t systick_get_ms(void)
{
    return g_systick_ms;
}

static void systick_delay_ms(uint32_t delay_ms)
{
    uint32_t start = systick_get_ms();
    while ((systick_get_ms() - start) < delay_ms) {
        __WFI(); /* Sleep until next interrupt */
    }
}

static void uart_puts(mss_uart_instance_t *uart, const char *s)
{
    uint32_t len = 0u;
    while (s[len] != '\0') {
        len++;
    }
    MSS_UART_polled_tx(uart, (const uint8_t *)s, len);
}

int main(void)
{
    bsp_init();
    mss_uart_instance_t *uart = bsp_get_debug_uart();

    /* Refresh SystemCoreClock from SmartFusion2 clock registers */
    SystemCoreClockUpdate();

    /* Configure SysTick for a 1 ms interrupt period */
    if (SysTick_Config(SystemCoreClock / 1000u) != 0u) {
        uart_puts(uart, "ERROR: SysTick_Config failed!\r\n");
        while (1) {
            /* Reload value exceeded 24-bit counter limit */
        }
    }

    char msg[96];
    snprintf(msg, sizeof(msg),
             "\r\nSmartFusion2 SysTick Timer Example (SystemCoreClock = %lu Hz)\r\n",
             (unsigned long)SystemCoreClock);
    uart_puts(uart, msg);

    /* Optional brief startup delay using blocking helper */
    systick_delay_ms(100u);

    uint32_t last_led_ms  = systick_get_ms();
    uint32_t last_uart_ms = systick_get_ms();

    while (1) {
        uint32_t now = systick_get_ms();

        /* Task 1: Toggle LED0 every 500 ms (non-blocking) */
        if ((now - last_led_ms) >= 500u) {
            last_led_ms += 500u;
            bsp_led_toggle(0);
        }

        /* Task 2: Print uptime every 1000 ms (non-blocking) */
        if ((now - last_uart_ms) >= 1000u) {
            last_uart_ms += 1000u;
            snprintf(msg, sizeof(msg), "Uptime: %lu ms\r\n", (unsigned long)now);
            uart_puts(uart, msg);
        }
    }

    return 0;
}