#include "bsp.h"
#include "board_config.h"

void bsp_init(void) {
    MSS_GPIO_init();
    MSS_GPIO_config(BOARD_LED0_GPIO, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_set_output(BOARD_LED0_GPIO, 0);

    MSS_UART_init(
        BOARD_DEBUG_UART,
        115200u,
        MSS_UART_DATA_8_BITS | MSS_UART_NO_PARITY | MSS_UART_ONE_STOP_BIT
    );
}

void bsp_led_toggle(uint8_t led_idx) {
    if (led_idx == 0) {
        uint32_t current = (MSS_GPIO_get_outputs() >> BOARD_LED0_GPIO) & 1u;
        MSS_GPIO_set_output(BOARD_LED0_GPIO, (uint8_t)(!current));
    }
}

void bsp_led_set(uint8_t led_idx, uint8_t state) {
    if (led_idx == 0) {
        MSS_GPIO_set_output(BOARD_LED0_GPIO, state ? 1u : 0u);
    }
}

mss_uart_instance_t* bsp_get_debug_uart(void) {
    return BOARD_DEBUG_UART;
}

mss_spi_instance_t* bsp_get_user_spi(void) {
    return BOARD_USER_SPI;
}

// Add to bsp/m2s025_creative/bsp_m2s025_creative.c
mss_spi_instance_t* bsp_get_flash_spi(void)
{
    return &g_mss_spi0;
}

mss_spi_slave_t bsp_get_flash_ss(void)
{
    return MSS_SPI_SLAVE_0;
}

