/**
 * @file delay.c
 * @brief Blocking microsecond/millisecond delay using SmartFusion2 MSS Timer 1.
 *        Uses 32-bit tick factors clocked from APB0 (g_FrequencyPCLK0) so delays
 *        remain accurate across 50 MHz, 100 MHz, and 166 MHz SmartFusion2 designs.
 */
#include "delay.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "mss_timer.h"

static uint32_t s_ticks_per_us = 50u;
static uint32_t s_ticks_per_ms = 50000u;

void delay_init(uint32_t wSystemCoreClock)
{
    /* MSS Timer 1 is clocked by PCLK0 (APB_0), which may differ from Cortex-M3 FCLK */
    uint32_t timer_clk_hz = (g_FrequencyPCLK0 != 0u) ? g_FrequencyPCLK0 : wSystemCoreClock;

    s_ticks_per_us = timer_clk_hz / 1000000u;
    if (s_ticks_per_us == 0u) {
        s_ticks_per_us = 1u;
    }
    s_ticks_per_ms = timer_clk_hz / 1000u;
}

static void run_timer1_oneshot(uint32_t ticks)
{
    if (ticks == 0u) {
        return;
    }
    MSS_TIM1_init(MSS_TIMER_ONE_SHOT_MODE);
    MSS_TIM1_load_immediate(ticks);
    MSS_TIM1_disable_irq();
    MSS_TIM1_start();
    while (MSS_TIM1_get_current_value() > 0u) {
        /* Wait for countdown completion */
    }
    MSS_TIM1_stop();
}

void delay_us(uint32_t wMicro)
{
    run_timer1_oneshot(wMicro * s_ticks_per_us);
}

void delay_ms(uint32_t hwMill)
{
    /* Chunk large delays so (hwMill * s_ticks_per_ms) never overflows 32 bits */
    while (hwMill > 0u) {
        uint32_t step_ms = (hwMill > 1000u) ? 1000u : hwMill;
        run_timer1_oneshot(step_ms * s_ticks_per_ms);
        hwMill -= step_ms;
    }
}