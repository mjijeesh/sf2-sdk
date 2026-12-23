#include "lvgl_port.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"

void SysTick_Handler(void)
{
    lv_tick_inc(1u);
#if LVGL_PORT_USE_KEYPAD
    lvgl_port_keypad_tick_1ms();
#endif
}

void lvgl_port_tick_init(void)
{
    SystemCoreClockUpdate();
    (void)SysTick_Config(SystemCoreClock / 1000u);
}