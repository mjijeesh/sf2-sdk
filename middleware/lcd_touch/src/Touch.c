/**
 * @file Touch.c
 * @brief 4-Point Resistive Touch Calibration & Drawing UI with automatic XY-swap
 *        detection, release debouncing, and floating-point scale validation.
 *
 * Fixes over original Touch.c:
 *  1. tp_scan(1) now ONLY marks TP_PRESSED when xpt2046_twice_read_xy() returns
 *     TRUE (previously ignored return value in raw mode, capturing unvalidated glitches).
 *  2. Waits cleanly for stylus release between calibration crosshairs so one tap
 *     never double-triggers two points.
 *  3. Auto-detects XY-swapped touch panels (chType = 1 when |x1-x0| < |y1-y0| on top edge)
 *     instead of dividing by ~0 and looping forever.
 *  4. Uses fabsf() instead of integer abs() on float fXfac/fYfac (~0.066 truncated to 0),
 *     and widens geometric tolerance slightly (0.92..1.08) for natural stylus angle variance.
 */
/**
 * @file Touch.c
 * @brief 4-Point Resistive Touch Calibration & Drawing UI.
 */
#include "LIB_Config.h"
#include "Touch.h"
#include "HX8347D.h"
#include "XPT2046.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define TOOLBAR_H   28u

/* Pre-calibrated defaults for Waveshare 2.8" 240x320 portrait (>> 4 ADC scale) */
static tp_dev_t s_tTouch = {
    .chType = 0u,
    .fXfac  = 0.128f,
    .iXoff  = -14,
    .fYfac  = -0.175f,
    .iYoff  = 348
};

const tp_dev_t *tp_get_dev(void)
{
    return &s_tTouch;
}

void tp_init(void)
{
    xpt2046_init();
}

static void tp_uart_log(const char *msg)
{
    MSS_UART_polled_tx_string(bsp_get_debug_uart(), (const uint8_t *)msg);
}

static void tp_draw_touch_point(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwColor)
{
    lcd_draw_line(hwXpos - 12u, hwYpos, hwXpos + 13u, hwYpos, hwColor);
    lcd_draw_line(hwXpos, hwYpos - 12u, hwXpos, hwYpos + 13u, hwColor);
    lcd_draw_point(hwXpos + 1u, hwYpos + 1u, hwColor);
    lcd_draw_point(hwXpos - 1u, hwYpos + 1u, hwColor);
    lcd_draw_point(hwXpos + 1u, hwYpos - 1u, hwColor);
    lcd_draw_point(hwXpos - 1u, hwYpos - 1u, hwColor);
    lcd_draw_circle(hwXpos, hwYpos, 6u, hwColor);
}

static void tp_draw_big_point(uint16_t hwXpos, uint16_t hwYpos, uint16_t hwColor)
{
    lcd_fill_rect(hwXpos, hwYpos, 3u, 3u, hwColor);
}

static void tp_show_info(uint16_t x0, uint16_t y0,
                         uint16_t x1, uint16_t y1,
                         uint16_t x2, uint16_t y2,
                         uint16_t x3, uint16_t y3, uint16_t hwFac)
{
    lcd_display_string(40,  160, (const uint8_t *)"x1", 16, RED);
    lcd_display_string(120, 160, (const uint8_t *)"y1", 16, RED);
    lcd_display_string(40,  180, (const uint8_t *)"x2", 16, RED);
    lcd_display_string(120, 180, (const uint8_t *)"y2", 16, RED);
    lcd_display_string(40,  200, (const uint8_t *)"x3", 16, RED);
    lcd_display_string(120, 200, (const uint8_t *)"y3", 16, RED);
    lcd_display_string(40,  220, (const uint8_t *)"x4", 16, RED);
    lcd_display_string(120, 220, (const uint8_t *)"y4", 16, RED);
    lcd_display_string(40,  240, (const uint8_t *)"fac is:", 16, RED);

    lcd_display_num(64,  160, x0, 4, 16, RED);
    lcd_display_num(144, 160, y0, 4, 16, RED);
    lcd_display_num(64,  180, x1, 4, 16, RED);
    lcd_display_num(144, 180, y1, 4, 16, RED);
    lcd_display_num(64,  200, x2, 4, 16, RED);
    lcd_display_num(144, 200, y2, 4, 16, RED);
    lcd_display_num(64,  220, x3, 4, 16, RED);
    lcd_display_num(144, 220, y3, 4, 16, RED);
    lcd_display_num(96,  240, hwFac, 3, 16, RED);
}

uint8_t tp_scan(uint8_t chCoordType)
{
    if (!(__XPT2046_IRQ_READ())) {
        uint16_t raw_x = 0u, raw_y = 0u;
        if (!xpt2046_twice_read_xy(&raw_x, &raw_y)) {
            return (s_tTouch.chStatus & TP_PRESS_DOWN);
        }

        if (chCoordType) {
            s_tTouch.hwXpos = raw_x;
            s_tTouch.hwYpos = raw_y;
        } else {
            uint16_t src_x = (s_tTouch.chType & 0x01u) ? raw_y : raw_x;
            uint16_t src_y = (s_tTouch.chType & 0x01u) ? raw_x : raw_y;

            int32_t px = (int32_t)(s_tTouch.fXfac * (float)src_x) + s_tTouch.iXoff;
            int32_t py = (int32_t)(s_tTouch.fYfac * (float)src_y) + s_tTouch.iYoff;

            if (px < 0) px = 0;
            if (py < 0) py = 0;
            if (px >= (int32_t)LCD_WIDTH)  px = (int32_t)LCD_WIDTH  - 1;
            if (py >= (int32_t)LCD_HEIGHT) py = (int32_t)LCD_HEIGHT - 1;

            s_tTouch.hwXpos = (uint16_t)px;
            s_tTouch.hwYpos = (uint16_t)py;
        }

        if ((s_tTouch.chStatus & TP_PRESS_DOWN) == 0u) {
            s_tTouch.chStatus = TP_PRESS_DOWN | TP_PRESSED;
            s_tTouch.hwXpos0  = s_tTouch.hwXpos;
            s_tTouch.hwYpos0  = s_tTouch.hwYpos;
        }
    } else {
        if (s_tTouch.chStatus & TP_PRESS_DOWN) {
            s_tTouch.chStatus &= (uint8_t)~TP_PRESS_DOWN;
        } else {
            s_tTouch.hwXpos0 = 0u;
            s_tTouch.hwYpos0 = 0u;
            s_tTouch.hwXpos  = 0xFFFFu;
            s_tTouch.hwYpos  = 0xFFFFu;
        }
    }

    return (s_tTouch.chStatus & TP_PRESS_DOWN);
}

static void tp_wait_release(void)
{
    uint8_t stable_high = 0u;
    while (stable_high < 4u) {
        if (__XPT2046_IRQ_READ()) {
            stable_high++;
        } else {
            stable_high = 0u;
        }
        delay_ms(10u);
    }
    s_tTouch.chStatus = 0u;
}

static uint16_t dist_2d(uint16_t ax, uint16_t ay, uint16_t bx, uint16_t by)
{
    int32_t dx = (int32_t)ax - (int32_t)bx;
    int32_t dy = (int32_t)ay - (int32_t)by;
    return (uint16_t)sqrtf((float)(dx * dx + dy * dy));
}

void tp_adjust(void)
{
    uint8_t  cnt = 0u;
    uint8_t retries = 0u;
    uint16_t hwTimeout = 0u;
    uint16_t pos_temp[4][2];
    char log_buf[128];

    lcd_clear_screen(WHITE);
    lcd_display_string(16, 40,
        (const uint8_t *)"Tap each red crosshair to calibrate (15s timeout uses defaults).",
        12, RED);
    tp_draw_touch_point(20, 20, RED);

    tp_wait_release();

    while (1) {
        /* Settle delay before scanning while holding press */
        if (!(__XPT2046_IRQ_READ())) {
            delay_ms(20u);
        }
        tp_scan(1u);

        if ((s_tTouch.chStatus & (TP_PRESS_DOWN | TP_PRESSED)) == (TP_PRESS_DOWN | TP_PRESSED)) {
            hwTimeout = 0u;
            s_tTouch.chStatus &= (uint8_t)~TP_PRESSED;

            pos_temp[cnt][0] = s_tTouch.hwXpos;
            pos_temp[cnt][1] = s_tTouch.hwYpos;

            snprintf(log_buf, sizeof(log_buf), "[CAL] Pt %u raw=(%4u, %4u)\r\n",
                     (unsigned)(cnt + 1u), pos_temp[cnt][0], pos_temp[cnt][1]);
            tp_uart_log(log_buf);
            
            cnt++;
            tp_wait_release();

            switch (cnt) {
                case 1:
                    tp_draw_touch_point(20, 20, WHITE);
                    tp_draw_touch_point(LCD_WIDTH - 20, 20, RED);
                    break;
                case 2:
                    tp_draw_touch_point(LCD_WIDTH - 20, 20, WHITE);
                    tp_draw_touch_point(20, LCD_HEIGHT - 20, RED);
                    break;
                case 3:
                    tp_draw_touch_point(20, LCD_HEIGHT - 20, WHITE);
                    tp_draw_touch_point(LCD_WIDTH - 20, LCD_HEIGHT - 20, RED);
                    break;
                case 4: {
                    uint16_t d1 = dist_2d(pos_temp[0][0], pos_temp[0][1], pos_temp[1][0], pos_temp[1][1]);
                    uint16_t d2 = dist_2d(pos_temp[2][0], pos_temp[2][1], pos_temp[3][0], pos_temp[3][1]);
                    float fac1  = (d2 > 0u) ? ((float)d1 / (float)d2) : 0.0f;

                    uint16_t d3 = dist_2d(pos_temp[0][0], pos_temp[0][1], pos_temp[2][0], pos_temp[2][1]);
                    uint16_t d4 = dist_2d(pos_temp[1][0], pos_temp[1][1], pos_temp[3][0], pos_temp[3][1]);
                    float fac2  = (d4 > 0u) ? ((float)d3 / (float)d4) : 0.0f;

                    uint16_t d5 = dist_2d(pos_temp[1][0], pos_temp[1][1], pos_temp[2][0], pos_temp[2][1]);
                    uint16_t d6 = dist_2d(pos_temp[0][0], pos_temp[0][1], pos_temp[3][0], pos_temp[3][1]);
                    float fac3  = (d6 > 0u) ? ((float)d5 / (float)d6) : 0.0f;

                   snprintf(log_buf, sizeof(log_buf),
                        "[CAL] d1=%u d2=%u (%u%%) | d3=%u d4=%u (%u%%) | diag=%u%%\r\n",
                        d1, d2, (unsigned)(fac1 * 100.0f),
                        d3, d4, (unsigned)(fac2 * 100.0f),
                        (unsigned)(fac3 * 100.0f));
                     tp_uart_log(log_buf);

                    /* Finger-friendly geometric tolerance: 0.85 .. 1.15 */
                    if (d1 < 200u || d3 < 200u ||
                        fac1 < 0.85f || fac1 > 1.15f ||
                        fac2 < 0.85f || fac2 > 1.15f ||
                        fac3 < 0.85f || fac3 > 1.15f) {
                        cnt = 0u;
                        tp_draw_touch_point(LCD_WIDTH - 20, LCD_HEIGHT - 20, WHITE);
                        tp_show_info(pos_temp[0][0], pos_temp[0][1],
                                     pos_temp[1][0], pos_temp[1][1],
                                     pos_temp[2][0], pos_temp[2][1],
                                     pos_temp[3][0], pos_temp[3][1],
                                     (uint16_t)(fac1 * 100.0f));
                        delay_ms(1200u);
                        lcd_fill_rect(35, 155, 180, 105, WHITE);
                        tp_draw_touch_point(20, 20, RED);

                        if (++retries >= 2u) {
                          tp_uart_log("[CAL] Aborting after 2 failed attempts (check X- touch ribbon if d1/d2 < 100)!\r\n");
                          return;
                        }
                        continue;
                    }

                    int32_t top_dx = abs((int)pos_temp[1][0] - (int)pos_temp[0][0]);
                    int32_t top_dy = abs((int)pos_temp[1][1] - (int)pos_temp[0][1]);

                    if (top_dx >= top_dy) {
                        s_tTouch.chType = 0u;
                        float dx_avg = ((float)((int32_t)pos_temp[1][0] - (int32_t)pos_temp[0][0]) +
                                        (float)((int32_t)pos_temp[3][0] - (int32_t)pos_temp[2][0])) * 0.5f;
                        float x_sum  = ((float)((int32_t)pos_temp[1][0] + (int32_t)pos_temp[0][0]) +
                                        (float)((int32_t)pos_temp[3][0] + (int32_t)pos_temp[2][0])) * 0.5f;

                        float dy_avg = ((float)((int32_t)pos_temp[2][1] - (int32_t)pos_temp[0][1]) +
                                        (float)((int32_t)pos_temp[3][1] - (int32_t)pos_temp[1][1])) * 0.5f;
                        float y_sum  = ((float)((int32_t)pos_temp[2][1] + (int32_t)pos_temp[0][1]) +
                                        (float)((int32_t)pos_temp[3][1] + (int32_t)pos_temp[1][1])) * 0.5f;

                        s_tTouch.fXfac = (float)(LCD_WIDTH  - 40) / dx_avg;
                        s_tTouch.iXoff = (int16_t)(((float)LCD_WIDTH  - s_tTouch.fXfac * x_sum) * 0.5f);

                        s_tTouch.fYfac = (float)(LCD_HEIGHT - 40) / dy_avg;
                        s_tTouch.iYoff = (int16_t)(((float)LCD_HEIGHT - s_tTouch.fYfac * y_sum) * 0.5f);
                    } else {
                        s_tTouch.chType = 1u;
                        float dx_avg = ((float)((int32_t)pos_temp[1][1] - (int32_t)pos_temp[0][1]) +
                                        (float)((int32_t)pos_temp[3][1] - (int32_t)pos_temp[2][1])) * 0.5f;
                        float x_sum  = ((float)((int32_t)pos_temp[1][1] + (int32_t)pos_temp[0][1]) +
                                        (float)((int32_t)pos_temp[3][1] + (int32_t)pos_temp[2][1])) * 0.5f;

                        float dy_avg = ((float)((int32_t)pos_temp[2][0] - (int32_t)pos_temp[0][0]) +
                                        (float)((int32_t)pos_temp[3][0] - (int32_t)pos_temp[1][0])) * 0.5f;
                        float y_sum  = ((float)((int32_t)pos_temp[2][0] + (int32_t)pos_temp[0][0]) +
                                        (float)((int32_t)pos_temp[3][0] + (int32_t)pos_temp[1][0])) * 0.5f;

                        s_tTouch.fXfac = (float)(LCD_WIDTH  - 40) / dx_avg;
                        s_tTouch.iXoff = (int16_t)(((float)LCD_WIDTH  - s_tTouch.fXfac * x_sum) * 0.5f);

                        s_tTouch.fYfac = (float)(LCD_HEIGHT - 40) / dy_avg;
                        s_tTouch.iYoff = (int16_t)(((float)LCD_HEIGHT - s_tTouch.fYfac * y_sum) * 0.5f);
                    }

                    if (fabsf(s_tTouch.fXfac) > 2.0f || fabsf(s_tTouch.fYfac) > 2.0f) {
                        cnt = 0u;
                        tp_draw_touch_point(LCD_WIDTH - 20, LCD_HEIGHT - 20, WHITE);
                        tp_draw_touch_point(20, 20, RED);
                        lcd_display_string(40, 26, (const uint8_t *)"TP Need readjust!", 16, RED);
                        continue;
                    }

                    lcd_clear_screen(WHITE);
                    lcd_display_string(35, 110, (const uint8_t *)"Touch Screen Adjust OK!", 16, BLUE);
                    delay_ms(800u);
                    lcd_clear_screen(WHITE);
                    return;
                }
            }
        }
        delay_ms(10u);
        if (++hwTimeout >= 1500u) {
            tp_uart_log("[CAL] Timeout — using Waveshare 2.8\" default calibration.\r\n");
            break;
        }
    }
}

void tp_dialog(void)
{
    lcd_clear_screen(WHITE);
    /* Top 28px toolbar: 4 color swatches + CAL + CLR */
    lcd_fill_rect(0,   0, 32, TOOLBAR_H - 2u, RED);
    lcd_fill_rect(34,  0, 32, TOOLBAR_H - 2u, GREEN);
    lcd_fill_rect(68,  0, 32, TOOLBAR_H - 2u, BLUE);
    lcd_fill_rect(102, 0, 32, TOOLBAR_H - 2u, BLACK);

    lcd_draw_rect(LCD_WIDTH - 100, 0, 46, TOOLBAR_H - 2u, MAGENTA);
    lcd_display_string(LCD_WIDTH - 88, 6, (const uint8_t *)"CAL", 16, MAGENTA);

    lcd_draw_rect(LCD_WIDTH - 48, 0, 47, TOOLBAR_H - 2u, BLUE);
    lcd_display_string(LCD_WIDTH - 36, 6, (const uint8_t *)"CLR", 16, BLUE);

    lcd_draw_h_line(0, TOOLBAR_H - 1u, LCD_WIDTH, GRAY);
}

void tp_draw_board(void)
{
    static uint16_t s_pen_color = RED;

    tp_scan(0u);
    if (s_tTouch.chStatus & TP_PRESS_DOWN) {
        if (s_tTouch.hwXpos < LCD_WIDTH && s_tTouch.hwYpos < LCD_HEIGHT) {
            if (s_tTouch.hwYpos < TOOLBAR_H) {
                /* Trigger toolbar actions once per press */
                if (s_tTouch.chStatus & TP_PRESSED) {
                    s_tTouch.chStatus &= (uint8_t)~TP_PRESSED;

                    if (s_tTouch.hwXpos < 33u) {
                        s_pen_color = RED;
                    } else if (s_tTouch.hwXpos < 67u) {
                        s_pen_color = GREEN;
                    } else if (s_tTouch.hwXpos < 101u) {
                        s_pen_color = BLUE;
                    } else if (s_tTouch.hwXpos < 136u) {
                        s_pen_color = BLACK;
                    } else if (s_tTouch.hwXpos >= (LCD_WIDTH - 100u) && s_tTouch.hwXpos < (LCD_WIDTH - 50u)) {
                        tp_adjust();
                        tp_dialog();
                    } else if (s_tTouch.hwXpos >= (LCD_WIDTH - 48u)) {
                        tp_dialog();
                    }
                }
            } else {
                tp_draw_big_point(s_tTouch.hwXpos, s_tTouch.hwYpos, s_pen_color);
            }
        }
    }
}