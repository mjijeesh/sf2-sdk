#include "lcd_test_suite.h"
#include "bsp.h"
#include "LIB_Config.h"
#include "mss_timer.h"
#include "system_m2sxxx.h"
#include <stdio.h>

/* Measure elapsed microseconds using 32-bit MSS Timer 2 (clocked by PCLK0) */
static void bench_timer_start(void)
{
    MSS_TIM2_init(MSS_TIMER_ONE_SHOT_MODE);
    MSS_TIM2_load_immediate(0xFFFFFFFFu);
    MSS_TIM2_start();
}

static uint32_t bench_timer_stop_us(void)
{
    uint32_t remaining = MSS_TIM2_get_current_value();
    MSS_TIM2_stop();
    uint32_t elapsed_ticks = 0xFFFFFFFFu - remaining;
    uint32_t ticks_per_us  = (g_FrequencyPCLK0 != 0u) ? (g_FrequencyPCLK0 / 1000000u) : 50u;
    return elapsed_ticks / ticks_per_us;
}

static void uart_log(const char *msg)
{
    MSS_UART_polled_tx_string(bsp_get_debug_uart(), (const uint8_t *)msg);
}

/* Test 1: 8-Bar SMPTE Color Bars (verifies RGB565 channel order & color inversion) */
static void test_color_bars(void)
{
    static const uint16_t bars[8] = {
        WHITE, YELLOW, GBLUE, GREEN, MAGENTA, RED, BLUE, BLACK
    };
    const uint16_t bar_w = LCD_WIDTH / 8u;

    for (uint8_t i = 0; i < 8u; ++i) {
        lcd_fill_rect(i * bar_w, 0, bar_w, LCD_HEIGHT, bars[i]);
    }
    lcd_display_string(8, 8, (const uint8_t *)"1: RGB565 COLOR BARS", FONT_1608, BLACK);
}

/* Test 2: RGB565 Smooth Gradient Ramp (catches stuck/swapped MSB/LSB SPI bits) */
static void test_rgb_gradients(void)
{
    for (uint16_t y = 0; y < LCD_HEIGHT; ++y) {
        uint16_t band   = y / 107u; /* 3 horizontal bands: Red, Green, Blue */
        uint8_t  level5 = (uint8_t)(((y % 107u) * 31u) / 106u);
        uint8_t  level6 = (uint8_t)(((y % 107u) * 63u) / 106u);
        uint16_t color  = (band == 0u) ? (uint16_t)(level5 << 11) :
                          (band == 1u) ? (uint16_t)(level6 << 5)  :
                                         (uint16_t)(level5);

        lcd_draw_h_line(0u, y, LCD_WIDTH, color);
    }
    lcd_display_string(8, 8, (const uint8_t *)"2: R/G/B BIT GRADIENTS", FONT_1608, WHITE);
}


/* Test 3: 1-Pixel Border, Crosshair & Grid (verifies 240x320 alignment & off-by-one clipping) */
static void test_alignment_grid(void)
{
    lcd_clear_screen(BLACK);

    for (uint16_t x = 0; x < LCD_WIDTH; x += 20u) {
        lcd_draw_v_line(x, 0, LCD_HEIGHT, GRAY);
    }
    for (uint16_t y = 0; y < LCD_HEIGHT; y += 20u) {
        lcd_draw_h_line(0, y, LCD_WIDTH, GRAY);
    }

    /* Outer 1px white perimeter: all 4 edges must be visible without cropping */
    lcd_draw_rect(0, 0, LCD_WIDTH - 1u, LCD_HEIGHT - 1u, WHITE);
    lcd_draw_line(0, 0, LCD_WIDTH - 1u, LCD_HEIGHT - 1u, GREEN);
    lcd_draw_line(LCD_WIDTH - 1u, 0, 0, LCD_HEIGHT - 1u, GREEN);
    lcd_draw_circle(LCD_WIDTH / 2u, LCD_HEIGHT / 2u, 60u, RED);

    lcd_display_string(8, 8, (const uint8_t *)"3: GEOMETRY & 1PX BORDER", FONT_1608, YELLOW);
}

/* Test 4: High-Frequency Checkerboard (stresses SPI MOSI/SCK signal integrity) */
static void test_checkerboard_stress(void)
{
    const uint16_t tile = 16u;
    for (uint16_t y = 0; y < LCD_HEIGHT; y += tile) {
        for (uint16_t x = 0; x < LCD_WIDTH; x += tile) {
            uint16_t c = (((x / tile) + (y / tile)) & 1u) ? WHITE : BLACK;
            lcd_fill_rect(x, y, tile, tile, c);
        }
    }
    lcd_display_string(8, 8, (const uint8_t *)"4: SPI SIGNAL STRESS", FONT_1608, RED);
}

/* Test 5: Backlight GPIO Pulse & Quantitative Speed Benchmark */
static void test_backlight_and_benchmark(void)
{
    char msg[96];

    /* Verify LCD_BKL GPIO control */
    __LCD_BKL_CLR();
    delay_ms(250);
    __LCD_BKL_SET();

    /* Benchmark 1: Full-screen clear (240x320 = 76,800 pixels = 153,600 SPI bytes) */
    bench_timer_start();
    lcd_clear_screen(BLUE);
    uint32_t clear_us = bench_timer_stop_us();

    /* Benchmark 2: 50 filled rectangles (60x60) */
    bench_timer_start();
    for (uint16_t i = 0; i < 50u; ++i) {
        uint16_t x = (i * 17u) % (LCD_WIDTH - 60u);
        uint16_t y = (i * 23u) % (LCD_HEIGHT - 60u);
        lcd_fill_rect(x, y, 60u, 60u, (i & 1u) ? YELLOW : RED);
    }
    uint32_t rects_us = bench_timer_stop_us();

    uint32_t fps_x10 = (clear_us > 0u) ? (10000000u / clear_us) : 0u;
    uint32_t kbps    = (clear_us > 0u) ? ((153600u * 1000u) / clear_us) : 0u;

    lcd_clear_screen(BLACK);
    lcd_display_string(10, 20, (const uint8_t *)"LCD BENCHMARK RESULTS", FONT_1608, GREEN);

    snprintf(msg, sizeof(msg), "Full Clear: %lu.%02lu ms",
             (unsigned long)(clear_us / 1000u), (unsigned long)((clear_us % 1000u) / 10u));
    lcd_display_string(10, 60, (const uint8_t *)msg, FONT_1608, WHITE);

    snprintf(msg, sizeof(msg), "Frame Rate: %lu.%lu FPS",
             (unsigned long)(fps_x10 / 10u), (unsigned long)(fps_x10 % 10u));
    lcd_display_string(10, 85, (const uint8_t *)msg, FONT_1608, WHITE);

    snprintf(msg, sizeof(msg), "SPI Rate  : %lu KB/s", (unsigned long)kbps);
    lcd_display_string(10, 110, (const uint8_t *)msg, FONT_1608, WHITE);

    snprintf(msg, sizeof(msg), "50x Rects : %lu ms", (unsigned long)(rects_us / 1000u));
    lcd_display_string(10, 135, (const uint8_t *)msg, FONT_1608, WHITE);

    snprintf(msg, sizeof(msg),
             "\r\n[LCD BENCH] Clear=%lu us (%lu.%lu FPS, %lu KB/s) | 50xRect=%lu us\r\n",
             (unsigned long)clear_us,
             (unsigned long)(fps_x10 / 10u), (unsigned long)(fps_x10 % 10u),
             (unsigned long)kbps,
             (unsigned long)rects_us);
    uart_log(msg);
}

void lcd_run_diagnostics(void)
{
    uart_log("\r\n[LCD TEST] Starting LCD interface diagnostic suite...\r\n");

    test_color_bars();
    delay_ms(1200);

    test_rgb_gradients();
    delay_ms(1200);

    test_alignment_grid();
    delay_ms(1200);

    test_checkerboard_stress();
    delay_ms(1200);

    test_backlight_and_benchmark();
    delay_ms(2500);

    uart_log("[LCD TEST] Diagnostics complete. Launching touch calibration...\r\n");
}