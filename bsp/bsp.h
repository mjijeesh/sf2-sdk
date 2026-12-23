#ifndef BSP_H
#define BSP_H

#include <stdbool.h>
#include <stdint.h>
#include "mss_gpio.h"
#include "mss_uart.h"
#include "mss_spi.h"

void bsp_init(void);
void bsp_led_toggle(uint8_t led_idx);
void bsp_led_set(uint8_t led_idx, uint8_t state);

uint8_t bsp_button_read_raw(uint8_t btn_id);
bool    bsp_button_is_pressed(uint8_t btn_id);

mss_uart_instance_t* bsp_get_debug_uart(void);
mss_spi_instance_t*  bsp_get_user_spi(void);
mss_spi_instance_t*  bsp_get_flash_spi(void);
mss_spi_slave_t      bsp_get_flash_ss(void);

#endif /* BSP_H */