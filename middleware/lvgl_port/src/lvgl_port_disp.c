#include "lvgl_port.h"
#include "system_m2sxxx.h"

#if defined(SF2_USE_DISPLAY_ILI9488)
#include "ili9488.h"
#include "ac320007_config.h"
#else
#include "LIB_Config.h"
#include "HX8347D.h"
#include "delay.h"
#endif

#if LVGL_PORT_USE_TOUCH
#if defined(SF2_USE_TOUCH_MAXTOUCH)
#include "maxtouch.h"
#else
#include "Touch.h"
#endif
#endif

#if defined(LV_DRAW_BUF_STRIDE_ALIGN) && (LV_DRAW_BUF_STRIDE_ALIGN != 1)
#error "Partial flush expects tightly packed rows (LV_DRAW_BUF_STRIDE_ALIGN == 1)."
#endif

static uint8_t s_draw_buf[LVGL_PORT_HOR_RES * LVGL_PORT_BUF_LINES * 2u] __attribute__((aligned(8)));

void lvgl_port_hw_init(void)
{
#if defined(SF2_USE_DISPLAY_ILI9488)
    ac320007_hw_init();
    (void)ili9488_init(ILI9488_ROT_0);
    ili9488_fill_rect(0u, 0u, LVGL_PORT_HOR_RES, LVGL_PORT_VER_RES, 0x0000u);
#else
    delay_init(SystemCoreClock);
    lcd_shield_bus_init();
    __SD_CS_SET();
    __XPT2046_CS_SET();
    lcd_init();
#endif

#if LVGL_PORT_USE_TOUCH
#if defined(SF2_USE_TOUCH_MAXTOUCH)
    (void)maxtouch_init(AC320007_TOUCH_I2C_ADDR);
#else
    tp_init();
#endif
#endif
}

void lvgl_port_delay_ms(uint32_t ms)
{
#if defined(SF2_USE_DISPLAY_ILI9488)
    ac320007_hw_delay_ms(ms);
#else
    delay_ms(ms);
#endif
}

void lvgl_port_fault_banner(const char *msg)
{
#if defined(SF2_USE_DISPLAY_ILI9488)
    (void)msg;
    ili9488_fill_rect(0u, 0u, LVGL_PORT_HOR_RES, 36u, 0xF800u);
#else
    lcd_fill_rect(0u, 0u, LCD_WIDTH, 32u, RED);
    lcd_display_string(8u, 8u, (const uint8_t *)msg, FONT_1608, WHITE);
#endif
}

static void disp_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint32_t w      = (uint32_t)(area->x2 - area->x1 + 1);
    uint32_t h      = (uint32_t)(area->y2 - area->y1 + 1);
    uint32_t px_cnt = w * h;

#if defined(SF2_USE_DISPLAY_ILI9488)
    ili9488_set_window((uint16_t)area->x1, (uint16_t)area->y1,
                       (uint16_t)area->x2, (uint16_t)area->y2);
    ili9488_write_pixels_rgb565((const uint16_t *)px_map, px_cnt);
#else
    uint32_t byte_len = px_cnt * 2u;
#if LVGL_PORT_SWAP_RGB565_BYTES
    for (uint32_t i = 0u; i < px_cnt; ++i) {
        uint8_t lo          = px_map[i * 2u];
        px_map[i * 2u]      = px_map[i * 2u + 1u];
        px_map[i * 2u + 1u] = lo;
    }
#endif
    lcd_set_window((uint16_t)area->x1, (uint16_t)area->y1,
                   (uint16_t)area->x2, (uint16_t)area->y2);
    lcd_push_pixels(px_map, byte_len);
#endif

    lv_display_flush_ready(disp);
}

lv_display_t *lvgl_port_disp_init(void)
{
    lv_display_t *disp = lv_display_create(LVGL_PORT_HOR_RES, LVGL_PORT_VER_RES);
    lv_display_set_color_format(disp, LVGL_PORT_COLOR_FORMAT);
    lv_display_set_buffers(disp, s_draw_buf, NULL, sizeof(s_draw_buf),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, disp_flush_cb);
    return disp;
}