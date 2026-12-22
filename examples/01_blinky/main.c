#include "bsp.h"

static void delay_cycles(volatile uint32_t count) {
    while (count--) {
        __NOP();
    }
}

int main(void) {
    bsp_init();

    while (1) {
        bsp_led_toggle(0);
        delay_cycles(1000000);
    }
    return 0;
}
