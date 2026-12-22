#include "bsp.h"
#include "cli.h"
#include "spi_flash.h"

#include <stdbool.h>
#include <stdint.h>

/* Debugger-visible globals updated at boot and by CLI commands */
volatile uint8_t  g_last_mfr       = 0u;
volatile uint8_t  g_last_type      = 0u;
volatile uint8_t  g_last_cap       = 0u;
volatile uint8_t  g_last_status    = 0u;
volatile bool     g_last_verify_ok = false;

int main(void)
{
    bsp_init();
    cli_init();

    bool detected = spi_flash_init(bsp_get_flash_spi(), bsp_get_flash_ss());
    bsp_led_set(0, detected ? 1u : 0u);

    if (detected) {
        cli_exec("id");
    } else {
        cli_exec("help");
    }

    /* Print initial prompt */
    cli_exec("");

    while (1) {
        cli_poll();
    }

    return 0;
}
