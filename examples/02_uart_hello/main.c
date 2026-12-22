#include <string.h>
#include "bsp.h"

int main(void) {
    bsp_init();
    mss_uart_instance_t *uart = bsp_get_debug_uart();

    const uint8_t msg[] = "SmartFusion2 SDK: MMUART Ready!\r\n";
    MSS_UART_polled_tx(uart, msg, sizeof(msg) - 1);

    uint8_t rx_buf[1];
    while (1) {
        if (MSS_UART_get_rx(uart, rx_buf, 1) > 0) {
            MSS_UART_polled_tx(uart, rx_buf, 1);
            bsp_led_toggle(0);
        }
    }
    return 0;
}
