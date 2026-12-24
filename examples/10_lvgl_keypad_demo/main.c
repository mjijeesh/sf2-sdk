/**
 * @file main.c
 * @brief SmartFusion2 Creative Board - Touch-Free LVGL v9 UI using SW2 (GPIO8) & SW3 (GPIO9).
 *        Supports both 320x480 AC320007 (ILI9488) and 240x320 Waveshare (HX8347D).
 *        SW1 on the Creative Board is DEVRST_N (Hardware Reset).
 *
 * Button Map:
 *   - SW2 Short (< 650 ms) : Next Item (LV_KEY_NEXT)
 *   - SW2 Long  (>= 650 ms): Previous Item (LV_KEY_PREV)
 *   - SW3 Short (< 650 ms) : Select / Toggle Focused Item (LV_KEY_ENTER)
 *   - SW3 Long  (>= 650 ms): Toggle Page (1: Controls <-> 2: Gauges)
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "bsp.h"
#include "board_config.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "mss_uart.h"
#include "lvgl_port.h"

/* Resolution-adaptive layout metrics (240x320 HX8347D vs 320x480 ILI9488) */
#define KP_TABVIEW_Y        26
#define KP_TABBAR_H         28
#define KP_TABVIEW_H        ((int32_t)LVGL_PORT_VER_RES - 50)
#define KP_PAGE_H           (KP_TABVIEW_H - KP_TABBAR_H - 12)
#define KP_FULL_W           ((int32_t)LVGL_PORT_HOR_RES - 26)
#define KP_THIRD_W          (((int32_t)LVGL_PORT_HOR_RES - 32) / 3)
#define KP_ARC_SIZE         (((int32_t)LVGL_PORT_VER_RES >= 480) ? 168 : 110)
#define KP_ROW_STEP         (((int32_t)LVGL_PORT_VER_RES >= 480) ? 48 : 34)
#define KP_BTN_H            (((int32_t)LVGL_PORT_VER_RES >= 480) ? 40 : 32)

extern uint32_t g_pfnVectors[];

static const char *const k_mode_names[3] = { "Manual", "Triangle", "Pulse" };
static const uint16_t    k_rates_ms[4]   = { 100u, 250u, 500u, 1000u };

typedef struct {
    lv_indev_t *keypad;
    lv_group_t *grp_controls;
    lv_group_t *grp_gauges;
    lv_style_t  focus_style;

    lv_obj_t   *tabview;
    lv_obj_t   *hdr_key_lbl;
    lv_obj_t   *hb_led;

    lv_obj_t   *btn_mode_lbl;
    lv_obj_t   *btn_rate_lbl;

    lv_obj_t   *summary_lbl;
    lv_obj_t   *arc;
    lv_obj_t   *arc_lbl;
    lv_obj_t   *bar;
    lv_obj_t   *alert_led;

    lv_timer_t *telem_timer;

    uint8_t     mode_idx;
    uint8_t     rate_idx;
    uint8_t     active_page;
    int32_t     level;
    uint32_t    phase;
    uint32_t    action_cnt;
    uint32_t    badge_expire_ms;
    bool        alert_en;
} keypad_ui_t;

static keypad_ui_t s_ui;

static void uart_puts(const char *msg)
{
    MSS_UART_polled_tx_string(bsp_get_debug_uart(), (const uint8_t *)msg);
}

void HardFault_Handler(void)
{
    lvgl_port_fault_banner("HARDFAULT IN LVGL!");
    uart_puts("\r\n[FATAL] HardFault_Handler hit!\r\n");
    while (1) {
        ;
    }
}

static void add_focusable_item(lv_group_t *grp, lv_obj_t *obj)
{
    lv_obj_add_style(obj, &s_ui.focus_style, LV_STATE_FOCUS_KEY);
    lv_group_add_obj(grp, obj);
}

static void refresh_meta_labels(void)
{
    char buf[40];

    snprintf(buf, sizeof(buf), "Mode: %s", k_mode_names[s_ui.mode_idx]);
    lv_label_set_text(s_ui.btn_mode_lbl, buf);

    snprintf(buf, sizeof(buf), "Rate: %u ms", (unsigned)k_rates_ms[s_ui.rate_idx]);
    lv_label_set_text(s_ui.btn_rate_lbl, buf);

    snprintf(buf, sizeof(buf), "%s | %u ms | Act:%lu",
             k_mode_names[s_ui.mode_idx],
             (unsigned)k_rates_ms[s_ui.rate_idx],
             (unsigned long)s_ui.action_cnt);
    lv_label_set_text(s_ui.summary_lbl, buf);
}

static void refresh_gauge_values(void)
{
    char buf[16];

    lv_arc_set_value(s_ui.arc, s_ui.level);
    lv_bar_set_value(s_ui.bar, s_ui.level, LV_ANIM_OFF);

    snprintf(buf, sizeof(buf), "%ld%%", (long)s_ui.level);
    lv_label_set_text(s_ui.arc_lbl, buf);

    if (s_ui.alert_en && s_ui.level > 75) {
        lv_led_set_color(s_ui.alert_led, lv_color_hex(0xEF4444));
        lv_led_on(s_ui.alert_led);
    } else {
        lv_led_set_color(s_ui.alert_led, lv_color_hex(0x334155));
        lv_led_off(s_ui.alert_led);
    }
}

static void set_active_page(uint32_t page_idx)
{
    uint8_t target = (uint8_t)(page_idx & 1u);
    s_ui.active_page = target;

    refresh_meta_labels();
    refresh_gauge_values();

    lv_tabview_set_active(s_ui.tabview, target, LV_ANIM_OFF);
    lv_indev_set_group(s_ui.keypad, (target == 0u) ? s_ui.grp_controls : s_ui.grp_gauges);

    /* Force clean full-container repaint across the tab surface */
    lv_obj_invalidate(s_ui.tabview);
}

/* --- SW3 Short-Press (LV_KEY_ENTER) Widget Callbacks ---------------------- */

static void sw_led0_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        bsp_led_set(0u, on ? 1u : 0u);
        s_ui.action_cnt++;
        refresh_meta_labels();
    }
}

static void sw_led1_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        bsp_led_set(1u, on ? 1u : 0u);
        s_ui.action_cnt++;
        refresh_meta_labels();
    }
}

static void btn_mode_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        s_ui.mode_idx = (uint8_t)((s_ui.mode_idx + 1u) % 3u);
        s_ui.action_cnt++;
        refresh_meta_labels();
    }
}

static void btn_rate_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        s_ui.rate_idx = (uint8_t)((s_ui.rate_idx + 1u) % 4u);
        s_ui.action_cnt++;
        if (s_ui.telem_timer != NULL) {
            lv_timer_set_period(s_ui.telem_timer, k_rates_ms[s_ui.rate_idx]);
        }
        refresh_meta_labels();
    }
}

static void cb_alert_event(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        s_ui.alert_en = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        s_ui.action_cnt++;
        refresh_meta_labels();
        refresh_gauge_values();
    }
}

static void btn_open_gauges_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        s_ui.action_cnt++;
        set_active_page(1u);
    }
}

static void btn_back_controls_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        s_ui.action_cnt++;
        set_active_page(0u);
    }
}

static void btn_step_dec_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        s_ui.mode_idx = 0u;
        s_ui.level = (s_ui.level >= 10) ? (s_ui.level - 10) : 100;
        s_ui.action_cnt++;
        refresh_meta_labels();
        refresh_gauge_values();
    }
}

static void btn_step_inc_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        s_ui.mode_idx = 0u;
        s_ui.level = (s_ui.level <= 90) ? (s_ui.level + 10) : 0;
        s_ui.action_cnt++;
        refresh_meta_labels();
        refresh_gauge_values();
    }
}

/* --- Periodic Timers & Long-Press Dispatcher ------------------------------ */

static void telemetry_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    s_ui.phase++;

    if (s_ui.mode_idx == 1u) {
        uint32_t cyc = s_ui.phase % 40u;
        s_ui.level = (cyc <= 20u) ? (int32_t)(cyc * 5u) : (int32_t)((40u - cyc) * 5u);
    } else if (s_ui.mode_idx == 2u) {
        s_ui.level = ((s_ui.phase & 1u) != 0u) ? 85 : 20;
    } else {
        return;
    }

    /* Only invalidate gauge widgets while Tab 2 (Gauges) is visible */
    if (s_ui.active_page == 1u) {
        refresh_gauge_values();
    }
}

static void show_key_badge(const char *txt, uint32_t rgb_hex)
{
    lv_label_set_text(s_ui.hdr_key_lbl, txt);
    lv_obj_set_style_text_color(s_ui.hdr_key_lbl, lv_color_hex(rgb_hex), 0);
    s_ui.badge_expire_ms = lv_tick_get() + 650u;
}

static void button_monitor_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    static uint8_t s_hb_div = 0u;
    lvgl_btn_event_t evt;

    while ((evt = lvgl_port_keypad_pop_event()) != LVGL_BTN_EVT_NONE) {
        switch (evt) {
            case LVGL_BTN_EVT_SW2_SHORT:
                show_key_badge("[SW2 NEXT]", 0x38BDF8);
                uart_puts("[KEY] SW2 Short -> Next Item\r\n");
                break;

            case LVGL_BTN_EVT_SW2_LONG:
                show_key_badge("[SW2 PREV]", 0xF59E0B);
                uart_puts("[KEY] SW2 Long  -> Previous Item\r\n");
                break;

            case LVGL_BTN_EVT_SW3_SHORT:
                show_key_badge("[SW3 SEL]", 0x22C55E);
                uart_puts("[KEY] SW3 Short -> Select / Toggle\r\n");
                break;

            case LVGL_BTN_EVT_SW3_LONG: {
                uint32_t next_page = (s_ui.active_page + 1u) & 1u;
                s_ui.action_cnt++;
                set_active_page(next_page);
                show_key_badge("[SW3 PAGE]", 0xA855F7);
                uart_puts("[KEY] SW3 Long  -> Switched Page\r\n");
                break;
            }

            default:
                break;
        }
    }

    uint8_t  sw_num  = 0u;
    uint32_t held_ms = 0u;
    if (lvgl_port_keypad_is_holding(&sw_num, &held_ms) && held_ms < LVGL_PORT_KEY_LONG_PRESS_MS) {
        char hold_txt[20];
        snprintf(hold_txt, sizeof(hold_txt), "[SW%u %lums]",
                 (unsigned)sw_num, (unsigned long)held_ms);
        lv_label_set_text(s_ui.hdr_key_lbl, hold_txt);
        lv_obj_set_style_text_color(s_ui.hdr_key_lbl, lv_color_hex(0xE2E8F0), 0);
    } else if ((int32_t)(lv_tick_get() - s_ui.badge_expire_ms) >= 0) {
        lv_label_set_text(s_ui.hdr_key_lbl, "[IDLE]");
        lv_obj_set_style_text_color(s_ui.hdr_key_lbl, lv_color_hex(0x94A3B8), 0);
    }

    if (++s_hb_div >= 12u) {
        s_hb_div = 0u;
        lv_led_toggle(s_ui.hb_led);
    }
}

/* --- UI Construction ------------------------------------------------------ */

static void style_tab_page(lv_obj_t *tab)
{
    lv_obj_set_style_pad_all(tab, 6, 0);
    lv_obj_set_style_bg_color(tab, lv_color_hex(0x111827), 0);
    lv_obj_set_style_bg_opa(tab, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(tab, false);
}

static void build_controls_tab(lv_obj_t *tab)
{
    style_tab_page(tab);

    const int32_t r0_y    = 6;
    const int32_t r1_y    = r0_y + KP_ROW_STEP;
    const int32_t mode_y  = r1_y + KP_ROW_STEP + 2;
    const int32_t rate_y  = mode_y + KP_BTN_H + (((int32_t)LVGL_PORT_VER_RES >= 480) ? 16 : 8);
    const int32_t cb_y    = rate_y + KP_BTN_H + (((int32_t)LVGL_PORT_VER_RES >= 480) ? 20 : 10);
    const int32_t go_y    = KP_PAGE_H - KP_BTN_H - 12;

    lv_obj_t *lbl0 = lv_label_create(tab);
    lv_label_set_text(lbl0, "Board LED0 (GPIO0)");
    lv_obj_align(lbl0, LV_ALIGN_TOP_LEFT, 4, r0_y);

    lv_obj_t *sw0 = lv_switch_create(tab);
    lv_obj_set_size(sw0, 46, 24);
    lv_obj_align(sw0, LV_ALIGN_TOP_RIGHT, -4, r0_y - 2);
    lv_obj_add_event_cb(sw0, sw_led0_cb, LV_EVENT_VALUE_CHANGED, NULL);
    add_focusable_item(s_ui.grp_controls, sw0);

    lv_obj_t *lbl1 = lv_label_create(tab);
    lv_label_set_text(lbl1, "Board LED1 (GPIO1)");
    lv_obj_align(lbl1, LV_ALIGN_TOP_LEFT, 4, r1_y);

    lv_obj_t *sw1 = lv_switch_create(tab);
    lv_obj_set_size(sw1, 46, 24);
    lv_obj_align(sw1, LV_ALIGN_TOP_RIGHT, -4, r1_y - 2);
    lv_obj_add_event_cb(sw1, sw_led1_cb, LV_EVENT_VALUE_CHANGED, NULL);
    add_focusable_item(s_ui.grp_controls, sw1);

    lv_obj_t *btn_mode = lv_button_create(tab);
    lv_obj_set_size(btn_mode, KP_FULL_W, KP_BTN_H);
    lv_obj_align(btn_mode, LV_ALIGN_TOP_MID, 0, mode_y);
    lv_obj_add_event_cb(btn_mode, btn_mode_cb, LV_EVENT_CLICKED, NULL);
    s_ui.btn_mode_lbl = lv_label_create(btn_mode);
    lv_obj_center(s_ui.btn_mode_lbl);
    add_focusable_item(s_ui.grp_controls, btn_mode);

    lv_obj_t *btn_rate = lv_button_create(tab);
    lv_obj_set_size(btn_rate, KP_FULL_W, KP_BTN_H);
    lv_obj_align(btn_rate, LV_ALIGN_TOP_MID, 0, rate_y);
    lv_obj_add_event_cb(btn_rate, btn_rate_cb, LV_EVENT_CLICKED, NULL);
    s_ui.btn_rate_lbl = lv_label_create(btn_rate);
    lv_obj_center(s_ui.btn_rate_lbl);
    add_focusable_item(s_ui.grp_controls, btn_rate);

    lv_obj_t *cb = lv_checkbox_create(tab);
    lv_checkbox_set_text(cb, "Alert Over 75%");
    lv_obj_add_state(cb, LV_STATE_CHECKED);
    lv_obj_align(cb, LV_ALIGN_TOP_LEFT, 6, cb_y);
    lv_obj_add_event_cb(cb, cb_alert_event, LV_EVENT_VALUE_CHANGED, NULL);
    add_focusable_item(s_ui.grp_controls, cb);

    lv_obj_t *btn_go = lv_button_create(tab);
    lv_obj_set_size(btn_go, KP_FULL_W, KP_BTN_H + 2);
    lv_obj_align(btn_go, LV_ALIGN_TOP_MID, 0, go_y);
    lv_obj_set_style_bg_color(btn_go, lv_color_hex(0x0284C7), 0);
    lv_obj_add_event_cb(btn_go, btn_open_gauges_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *go_lbl = lv_label_create(btn_go);
    lv_label_set_text(go_lbl, "Open Live Gauges ->");
    lv_obj_center(go_lbl);
    add_focusable_item(s_ui.grp_controls, btn_go);
}

static void build_gauges_tab(lv_obj_t *tab)
{
    style_tab_page(tab);

    const int32_t arc_y  = ((int32_t)LVGL_PORT_VER_RES >= 480) ? 34 : 22;
    const int32_t bar_y  = arc_y + KP_ARC_SIZE + (((int32_t)LVGL_PORT_VER_RES >= 480) ? 24 : 10);
    const int32_t btns_y = KP_PAGE_H - KP_BTN_H - 14;

    s_ui.summary_lbl = lv_label_create(tab);
    lv_obj_set_style_text_color(s_ui.summary_lbl, lv_color_hex(0x94A3B8), 0);
    lv_obj_align(s_ui.summary_lbl, LV_ALIGN_TOP_LEFT, 4, 2);

    s_ui.alert_led = lv_led_create(tab);
    lv_obj_set_size(s_ui.alert_led, 14, 14);
    lv_obj_align(s_ui.alert_led, LV_ALIGN_TOP_RIGHT, -6, 2);

    s_ui.arc = lv_arc_create(tab);
    lv_obj_set_size(s_ui.arc, KP_ARC_SIZE, KP_ARC_SIZE);
    lv_arc_set_rotation(s_ui.arc, 135);
    lv_arc_set_bg_angles(s_ui.arc, 0, 270);
    lv_arc_set_range(s_ui.arc, 0, 100);
    /* Hide knob cleanly without stripping widget part styles */
    lv_obj_set_style_bg_opa(s_ui.arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_ui.arc, 0, LV_PART_KNOB);
    lv_obj_set_clickable(s_ui.arc, false);
    lv_obj_align(s_ui.arc, LV_ALIGN_TOP_MID, 0, arc_y);

    s_ui.arc_lbl = lv_label_create(s_ui.arc);
#if LV_FONT_MONTSERRAT_20
    lv_obj_set_style_text_font(s_ui.arc_lbl, &lv_font_montserrat_20, 0);
#endif
    lv_obj_set_style_text_color(s_ui.arc_lbl, lv_color_hex(0x38BDF8), 0);
    lv_obj_center(s_ui.arc_lbl);

    s_ui.bar = lv_bar_create(tab);
    lv_obj_set_size(s_ui.bar, KP_FULL_W - 4, 14);
    lv_bar_set_range(s_ui.bar, 0, 100);
    lv_obj_align(s_ui.bar, LV_ALIGN_TOP_MID, 0, bar_y);

    lv_obj_t *btn_dec = lv_button_create(tab);
    lv_obj_set_size(btn_dec, KP_THIRD_W, KP_BTN_H + 4);
    lv_obj_align(btn_dec, LV_ALIGN_TOP_LEFT, 4, btns_y);
    lv_obj_add_event_cb(btn_dec, btn_step_dec_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *dec_lbl = lv_label_create(btn_dec);
    lv_label_set_text(dec_lbl, "-10%");
    lv_obj_center(dec_lbl);
    add_focusable_item(s_ui.grp_gauges, btn_dec);

    lv_obj_t *btn_inc = lv_button_create(tab);
    lv_obj_set_size(btn_inc, KP_THIRD_W, KP_BTN_H + 4);
    lv_obj_align(btn_inc, LV_ALIGN_TOP_MID, 0, btns_y);
    lv_obj_add_event_cb(btn_inc, btn_step_inc_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *inc_lbl = lv_label_create(btn_inc);
    lv_label_set_text(inc_lbl, "+10%");
    lv_obj_center(inc_lbl);
    add_focusable_item(s_ui.grp_gauges, btn_inc);

    lv_obj_t *btn_back = lv_button_create(tab);
    lv_obj_set_size(btn_back, KP_THIRD_W, KP_BTN_H + 4);
    lv_obj_align(btn_back, LV_ALIGN_TOP_RIGHT, -4, btns_y);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x475569), 0);
    lv_obj_add_event_cb(btn_back, btn_back_controls_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *back_lbl = lv_label_create(btn_back);
    lv_label_set_text(back_lbl, "Menu");
    lv_obj_center(back_lbl);
    add_focusable_item(s_ui.grp_gauges, btn_back);
}

static void build_keypad_ui(lv_display_t *disp)
{
    s_ui.mode_idx    = 0u;
    s_ui.rate_idx    = 1u;
    s_ui.active_page = 0u;
    s_ui.level       = 60;
    s_ui.alert_en    = true;

    lv_style_init(&s_ui.focus_style);
    lv_style_set_outline_width(&s_ui.focus_style, 2);
    lv_style_set_outline_pad(&s_ui.focus_style, 2);
    lv_style_set_outline_color(&s_ui.focus_style, lv_color_hex(0x38BDF8));
    lv_style_set_outline_opa(&s_ui.focus_style, LV_OPA_COVER);

    lv_group_set_default(NULL);
    s_ui.grp_controls = lv_group_create();
    s_ui.grp_gauges   = lv_group_create();
    lv_group_set_wrap(s_ui.grp_controls, true);
    lv_group_set_wrap(s_ui.grp_gauges, true);

    s_ui.keypad = lvgl_port_keypad_init(disp, s_ui.grp_controls);

    uint8_t sw2_idle = 0u, sw3_idle = 0u;
    char log_buf[96];
    lvgl_port_keypad_get_idle_levels(&sw2_idle, &sw3_idle);
    snprintf(log_buf, sizeof(log_buf),
             "[KEYPAD] Latched idle levels: SW2(GPIO8)=%u, SW3(GPIO9)=%u\r\n",
             (unsigned)sw2_idle, (unsigned)sw3_idle);
    uart_puts(log_buf);

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F17), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SF2 SW2/SW3 UI");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE2E8F0), 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 8, 5);

    s_ui.hdr_key_lbl = lv_label_create(scr);
    lv_label_set_text(s_ui.hdr_key_lbl, "[IDLE]");
    lv_obj_set_style_text_color(s_ui.hdr_key_lbl, lv_color_hex(0x94A3B8), 0);
    lv_obj_align(s_ui.hdr_key_lbl, LV_ALIGN_TOP_RIGHT, -26, 5);

    s_ui.hb_led = lv_led_create(scr);
    lv_obj_set_size(s_ui.hb_led, 12, 12);
    lv_led_set_color(s_ui.hb_led, lv_color_hex(0x22C55E));
    lv_obj_align(s_ui.hb_led, LV_ALIGN_TOP_RIGHT, -8, 7);

    s_ui.tabview = lv_tabview_create(scr);
    lv_obj_set_size(s_ui.tabview, (int32_t)LVGL_PORT_HOR_RES, KP_TABVIEW_H);
    lv_obj_align(s_ui.tabview, LV_ALIGN_TOP_MID, 0, KP_TABVIEW_Y);
    lv_tabview_set_tab_bar_size(s_ui.tabview, KP_TABBAR_H);
    lv_obj_set_style_bg_color(s_ui.tabview, lv_color_hex(0x111827), 0);
    lv_obj_set_style_bg_opa(s_ui.tabview, LV_OPA_COVER, 0);

    lv_obj_t *tab_ctrl   = lv_tabview_add_tab(s_ui.tabview, "1: Controls");
    lv_obj_t *tab_gauges = lv_tabview_add_tab(s_ui.tabview, "2: Gauges");

    build_controls_tab(tab_ctrl);
    build_gauges_tab(tab_gauges);
    refresh_meta_labels();
    refresh_gauge_values();

    lv_obj_t *hint = lv_label_create(scr);
    lv_label_set_text(hint, "SW2:Next/Prev | SW3:Sel/Page");
    lv_obj_set_style_text_color(hint, lv_color_hex(0x7EE787), 0);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -4);

    s_ui.telem_timer = lv_timer_create(telemetry_timer_cb, k_rates_ms[s_ui.rate_idx], NULL);
    lv_timer_create(button_monitor_timer_cb, 40u, NULL);
}

int main(void)
{
    SCB->VTOR = (uint32_t)g_pfnVectors;
    __enable_irq();

    bsp_init();
    lvgl_port_hw_init();

#if defined(SF2_USE_DISPLAY_ILI9488)
    uart_puts("\r\n[LVGL] Starting 10_lvgl_keypad_demo (AC320007 320x480 ILI9488, Touch Disabled)\r\n");
#else
    uart_puts("\r\n[LVGL] Starting 10_lvgl_keypad_demo (Waveshare 240x320 HX8347D, Touch Disabled)\r\n");
#endif
    uart_puts("       SW2 (GPIO8): Tap = Next Item   | Hold 650ms = Prev Item\r\n");
    uart_puts("       SW3 (GPIO9): Tap = Select/Tog  | Hold 650ms = Switch Page\r\n");

    lv_init();
    lvgl_port_tick_init();
    lv_display_t *disp = lvgl_port_disp_init();

    build_keypad_ui(disp);
    lv_refr_now(disp);

    while (1) {
        uint32_t tick_before = lv_tick_get();
        uint32_t wait_ms = lv_timer_handler();
        if (wait_ms > 15u) {
            wait_ms = 15u;
        }
        if (wait_ms == 0u) {
            wait_ms = 1u;
        }
        lvgl_port_delay_ms(wait_ms);

        if (lv_tick_get() == tick_before) {
            lv_tick_inc(wait_ms);
        }
    }
}