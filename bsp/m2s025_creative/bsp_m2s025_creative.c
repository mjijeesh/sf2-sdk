#include "bsp.h"
#include "board_config.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"

static uint8_t s_sw_idle_level[2] = { 1u, 1u };

void bsp_init(void)
{
    SYSREG->WDOG_CR = 0x00000000u;
    SystemCoreClockUpdate();

    MSS_GPIO_init();

    /* On-board LEDs */
    MSS_GPIO_config(BOARD_LED0_GPIO, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_LED1_GPIO, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_set_output(BOARD_LED0_GPIO, 0u);
    MSS_GPIO_set_output(BOARD_LED1_GPIO, 0u);

    /* On-board user pushbuttons: SW2 (GPIO8) and SW3 (GPIO9) */
    MSS_GPIO_config(BOARD_SW2_GPIO, MSS_GPIO_INPUT_MODE);
    MSS_GPIO_config(BOARD_SW3_GPIO, MSS_GPIO_INPUT_MODE);

    uint32_t in = MSS_GPIO_get_inputs();
    s_sw_idle_level[0] = (uint8_t)((in >> BOARD_SW2_GPIO) & 1u);
    s_sw_idle_level[1] = (uint8_t)((in >> BOARD_SW3_GPIO) & 1u);

    MSS_UART_init(
        BOARD_DEBUG_UART,
        BOARD_DEBUG_UART_BAUD,
        MSS_UART_DATA_8_BITS | MSS_UART_NO_PARITY | MSS_UART_ONE_STOP_BIT
    );
}

void bsp_led_toggle(uint8_t led_idx)
{
    mss_gpio_id_t pin;
    if (led_idx == 0u) {
        pin = BOARD_LED0_GPIO;
    } else if (led_idx == 1u) {
        pin = BOARD_LED1_GPIO;
    } else {
        return;
    }

    uint32_t current = (MSS_GPIO_get_outputs() >> pin) & 1u;
    MSS_GPIO_set_output(pin, (uint8_t)(!current));
}

void bsp_led_set(uint8_t led_idx, uint8_t state)
{
    if (led_idx == 0u) {
        MSS_GPIO_set_output(BOARD_LED0_GPIO, state ? 1u : 0u);
    } else if (led_idx == 1u) {
        MSS_GPIO_set_output(BOARD_LED1_GPIO, state ? 1u : 0u);
    }
}

uint8_t bsp_button_read_raw(uint8_t btn_id)
{
    uint32_t in = MSS_GPIO_get_inputs();
    if (btn_id == BOARD_SW2_ID) {
        return (uint8_t)((in >> BOARD_SW2_GPIO) & 1u);
    }
    if (btn_id == BOARD_SW3_ID) {
        return (uint8_t)((in >> BOARD_SW3_GPIO) & 1u);
    }
    return 0u;
}

bool bsp_button_is_pressed(uint8_t btn_id)
{
    if (btn_id <= BOARD_SW3_ID) {
        return (bsp_button_read_raw(btn_id) != s_sw_idle_level[btn_id]);
    }
    return false;
}

mss_uart_instance_t* bsp_get_debug_uart(void)
{
    return BOARD_DEBUG_UART;
}

mss_spi_instance_t* bsp_get_user_spi(void)
{
    return BOARD_USER_SPI;
}

mss_spi_slave_t bsp_get_flash_ss(void)
{
    return BOARD_FLASH_SPI_SLAVE;
}

mss_spi_instance_t* bsp_get_flash_spi(void)
{
    return BOARD_FLASH_SPI;
}