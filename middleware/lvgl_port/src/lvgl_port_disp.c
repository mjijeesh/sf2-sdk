#include "lvgl_port.h"
#include "LIB_Config.h"
#include "HX8347D.h"

#if defined(LV_DRAW_BUF_STRIDE_ALIGN) && (LV_DRAW_BUF_STRIDE_ALIGN != 1)
#error "HX8347D partial flush expects tightly packed rows (LV_DRAW_BUF_STRIDE_ALIGN == 1)."
#endif


static uint8_t s_draw_buf[LCD_WIDTH * LVGL_PORT_BUF_LINES * 2u] __attribute__((aligned(8)));

static void disp_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint32_t w        = (uint32_t)(area->x2 - area->x1 + 1);
    uint32_t h        = (uint32_t)(area->y2 - area->y1 + 1);
    uint32_t px_cnt   = w * h;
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
    lv_display_flush_ready(disp);
}

lv_display_t *lvgl_port_disp_init(void)
{
    lv_display_t *disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    lv_display_set_color_format(disp, LVGL_PORT_COLOR_FORMAT);
    lv_display_set_buffers(disp, s_draw_buf, NULL, sizeof(s_draw_buf),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, disp_flush_cb);
    return disp;
}