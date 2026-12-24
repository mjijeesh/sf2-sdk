/**
 * @file lvgl_workbench.c
 * @brief SmartFusion2 SDK - 3-Tab LVGL v9.6.1 Widgets Showcase with SW2/SW3 Navigation
 *        Supports both 320x480 AC320007 (ILI9488 + maXTouch) and 240x320 Waveshare
 *        (HX8347D + XPT2046) via lvgl_port backend selection.
 */
#include "lvgl_workbench.h"
#include "lvgl_port.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "bsp.h"
#include "board_config.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "mss_uart.h"

#define TAB_COUNT       3u
#define CHART_POINTS    24u

/* Resolution-adaptive layout metrics (240x320 HX8347D vs 320x480 ILI9488) */
#define UI_TAB_BAR_H    34
#define UI_CONTENT_W    ((int32_t)LVGL_PORT_HOR_RES - 28)
#define UI_HALF_BTN_W   (((int32_t)LVGL_PORT_HOR_RES - 32) / 2)
#define UI_ARC_SIZE     (((int32_t)LVGL_PORT_VER_RES >= 480) ? 164 : 114)
#define UI_BTN_H        (((int32_t)LVGL_PORT_VER_RES >= 480) ? 36 : 30)
#define UI_BOTTOM_Y     ((int32_t)LVGL_PORT_VER_RES - UI_TAB_BAR_H - UI_BTN_H - 24)
#define UI_ROW_STEP     (((int32_t)LVGL_PORT_VER_RES >= 480) ? 48 : 34)
#define UI_CHART_H      (UI_BOTTOM_Y - 36)

extern uint32_t g_pfnVectors[];

typedef struct {
    lv_indev_t        *keypad;
    lv_group_t        *grp_tabs[TAB_COUNT];
    lv_style_t         focus_style;

    lv_obj_t          *tabview;

    /* Tab 1: Gauges */
    lv_obj_t          *arc;
    lv_obj_t          *arc_val_lbl;
    lv_obj_t          *bar;
    lv_obj_t          *hb_led;
    lv_obj_t          *uptime_lbl;
    lv_obj_t          *status_lbl;
    lv_obj_t          *btn_sweep_lbl;

    /* Tab 2: Controls */
    lv_obj_t          *slider;
    lv_obj_t          *slider_lbl;
    lv_obj_t          *sw_led0;
    lv_obj_t          *sw_led1;
    lv_obj_t          *sw_pause;
    lv_obj_t          *cb_fast;

    /* Tab 3: Chart */
    lv_obj_t          *chart;
    lv_chart_series_t *ser_primary;
    lv_chart_series_t *ser_secondary;
    lv_timer_t        *telem_timer;

    /* Runtime state */
    uint32_t           uptime_sec;
    uint32_t           phase;
    uint32_t           badge_expire_ms;
    int32_t            setpoint;
    bool               pause_sweep;
} widgets_ui_t;

static widgets_ui_t s_ui;

static void uart_print(const char *msg)
{
    MSS_UART_polled_tx_string(bsp_get_debug_uart(), (const uint8_t *)msg);
}

void HardFault_Handler(void)
{
    lvgl_port_fault_banner("HARDFAULT IN LVGL!");
    uart_print("\r\n[FATAL] HardFault_Handler hit!\r\n");
    while (1) {
        ;
    }
}

static void add_focusable_item(uint32_t tab_idx, lv_obj_t *obj)
{
    if (tab_idx < TAB_COUNT && s_ui.grp_tabs[tab_idx] != NULL) {
        lv_obj_add_style(obj, &s_ui.focus_style, LV_STATE_FOCUS_KEY);
        lv_group_add_obj(s_ui.grp_tabs[tab_idx], obj);
    }
}

static void sync_setpoint_widgets(int32_t val)
{
    char buf[28];

    if (val < 0)   val = 0;
    if (val > 100) val = 100;
    s_ui.setpoint = val;

    if (s_ui.arc != NULL) {
        lv_arc_set_value(s_ui.arc, val);
    }
    if (s_ui.arc_val_lbl != NULL) {
        snprintf(buf, sizeof(buf), "%ld%%", (long)val);
        lv_label_set_text(s_ui.arc_val_lbl, buf);
    }
    if (s_ui.bar != NULL) {
        lv_bar_set_value(s_ui.bar, val, LV_ANIM_OFF);
    }
    if (s_ui.slider != NULL) {
        lv_slider_set_value(s_ui.slider, val, LV_ANIM_OFF);
    }
    if (s_ui.slider_lbl != NULL) {
        snprintf(buf, sizeof(buf), "Output Level: %ld%%", (long)val);
        lv_label_set_text(s_ui.slider_lbl, buf);
    }
}

static void set_pause_sweep_state(bool paused)
{
    s_ui.pause_sweep = paused;

    if (s_ui.sw_pause != NULL) {
        if (paused) {
            lv_obj_add_state(s_ui.sw_pause, LV_STATE_CHECKED);
        } else {
            lv_obj_remove_state(s_ui.sw_pause, LV_STATE_CHECKED);
        }
    }
    if (s_ui.btn_sweep_lbl != NULL) {
        lv_label_set_text(s_ui.btn_sweep_lbl, paused ? "Sweep: HOLD" : "Sweep: AUTO");
    }
}

static void bind_keypad_to_tab(uint32_t tab_idx)
{
    if (tab_idx >= TAB_COUNT) {
        tab_idx = 0u;
    }
#if LVGL_PORT_USE_KEYPAD
    if (s_ui.keypad != NULL && s_ui.grp_tabs[tab_idx] != NULL) {
        lv_indev_set_group(s_ui.keypad, s_ui.grp_tabs[tab_idx]);
    }
#endif
    lv_obj_invalidate(s_ui.tabview);
}

static void advance_active_tab(void)
{
    uint32_t next_tab = (lv_tabview_get_tab_active(s_ui.tabview) + 1u) % TAB_COUNT;
    lv_tabview_set_active(s_ui.tabview, next_tab, LV_ANIM_OFF);
    bind_keypad_to_tab(next_tab);
}

/* --- Widget Event Callbacks ----------------------------------------------- */

static void tabview_changed_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bind_keypad_to_tab(lv_tabview_get_tab_active(s_ui.tabview));
    }
}

static void next_tab_btn_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        advance_active_tab();
    }
}

/* Touch drag fires VALUE_CHANGED; SW3 (LV_KEY_ENTER) fires CLICKED from KEYPAD */
static void arc_or_slider_keypad_step_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        lv_indev_t *indev = lv_indev_active();
        if (indev != NULL && lv_indev_get_type(indev) == LV_INDEV_TYPE_KEYPAD) {
            set_pause_sweep_state(true);
            int32_t next_val = (s_ui.setpoint <= 90) ? (s_ui.setpoint + 10) : 0;
            sync_setpoint_widgets(next_val);
        }
    }
}

static void arc_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        sync_setpoint_widgets(lv_arc_get_value(s_ui.arc));
    }
}

static void slider_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        sync_setpoint_widgets(lv_slider_get_value(s_ui.slider));
    }
}

static void sweep_toggle_btn_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        set_pause_sweep_state(!s_ui.pause_sweep);
    }
}

static void led0_switch_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        bsp_led_set(0u, on ? 1u : 0u);
    }
}

static void led1_switch_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        bsp_led_set(1u, on ? 1u : 0u);
    }
}

static void pause_switch_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bool paused = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        set_pause_sweep_state(paused);
    }
}

static void fast_chart_cb_event(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED && s_ui.telem_timer != NULL) {
        bool fast = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        lv_timer_set_period(s_ui.telem_timer, fast ? 120u : 350u);
    }
}

static void reset_defaults_btn_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        bsp_led_set(0u, 0u);
        bsp_led_set(1u, 0u);
        lv_obj_remove_state(s_ui.sw_led0, LV_STATE_CHECKED);
        lv_obj_remove_state(s_ui.sw_led1, LV_STATE_CHECKED);
        lv_obj_remove_state(s_ui.cb_fast, LV_STATE_CHECKED);
        if (s_ui.telem_timer != NULL) {
            lv_timer_set_period(s_ui.telem_timer, 350u);
        }
        set_pause_sweep_state(false);
        sync_setpoint_widgets(65);
    }
}

static void chart_reset_btn_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        for (uint32_t i = 0u; i < CHART_POINTS; ++i) {
            lv_chart_set_next_value(s_ui.chart, s_ui.ser_primary, 0);
            lv_chart_set_next_value(s_ui.chart, s_ui.ser_secondary, 0);
        }
    }
}

/* --- Periodic Timers ------------------------------------------------------ */

static void telemetry_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    static const int8_t k_wave[16] = {
        0, 12, 22, 28, 30, 28, 22, 12, 0, -12, -22, -28, -30, -28, -22, -12
    };

    s_ui.phase++;

    if (!s_ui.pause_sweep) {
        uint32_t cyc = s_ui.phase % 80u;
        int32_t val = (cyc <= 40u) ? (int32_t)(10u + cyc * 2u)
                                   : (int32_t)(10u + (80u - cyc) * 2u);
        sync_setpoint_widgets(val);
    }

    int32_t base = s_ui.setpoint;
    int32_t ch1  = base + k_wave[s_ui.phase & 0x0Fu];
    int32_t ch2  = 100 - base + (k_wave[(s_ui.phase + 4u) & 0x0Fu] / 2);

    if (ch1 < 0)   ch1 = 0;
    if (ch1 > 100) ch1 = 100;
    if (ch2 < 0)   ch2 = 0;
    if (ch2 > 100) ch2 = 100;

    lv_chart_set_next_value(s_ui.chart, s_ui.ser_primary, ch1);
    lv_chart_set_next_value(s_ui.chart, s_ui.ser_secondary, ch2);
}

static void uptime_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    char buf[32];

    s_ui.uptime_sec++;
    uint32_t hrs  = (s_ui.uptime_sec / 3600u) % 24u;
    uint32_t mins = (s_ui.uptime_sec / 60u) % 60u;
    uint32_t secs = s_ui.uptime_sec % 60u;

    snprintf(buf, sizeof(buf), "Uptime  %02lu:%02lu:%02lu",
             (unsigned long)hrs, (unsigned long)mins, (unsigned long)secs);
    lv_label_set_text(s_ui.uptime_lbl, buf);

    lv_led_toggle(s_ui.hb_led);
}

static void set_status_badge(const char *msg, uint32_t rgb_hex)
{
    lv_label_set_text(s_ui.status_lbl, msg);
    lv_obj_set_style_text_color(s_ui.status_lbl, lv_color_hex(rgb_hex), 0);
    s_ui.badge_expire_ms = lv_tick_get() + 800u;
}

static void input_monitor_timer_cb(lv_timer_t *timer)
{
    (void)timer;

#if LVGL_PORT_USE_KEYPAD
    lvgl_btn_event_t evt;
    while ((evt = lvgl_port_keypad_pop_event()) != LVGL_BTN_EVT_NONE) {
        switch (evt) {
            case LVGL_BTN_EVT_SW2_SHORT:
                set_status_badge("Key: SW2 Short (Next Item)", 0x38BDF8);
                uart_print("[KEY] SW2 Short -> Next Item\r\n");
                break;

            case LVGL_BTN_EVT_SW2_LONG:
                set_status_badge("Key: SW2 Long (Prev Item)", 0xF59E0B);
                uart_print("[KEY] SW2 Long  -> Previous Item\r\n");
                break;

            case LVGL_BTN_EVT_SW3_SHORT:
                set_status_badge("Key: SW3 Short (Select)", 0x22C55E);
                uart_print("[KEY] SW3 Short -> Select / Step\r\n");
                break;

            case LVGL_BTN_EVT_SW3_LONG:
                advance_active_tab();
                set_status_badge("Key: SW3 Long (Next Tab)", 0xA855F7);
                uart_print("[KEY] SW3 Long  -> Next Tab\r\n");
                break;

            default:
                break;
        }
    }
#endif

#if LVGL_PORT_USE_TOUCH
    int32_t tx = 0, ty = 0;
    if (lvgl_port_get_touch_state(&tx, &ty)) {
        char buf[36];
        snprintf(buf, sizeof(buf), "Touch (%3ld, %3ld) [DN]", (long)tx, (long)ty);
        set_status_badge(buf, 0x7EE787);
        return;
    }
#endif

    if ((int32_t)(lv_tick_get() - s_ui.badge_expire_ms) >= 0) {
        lv_label_set_text(s_ui.status_lbl, "SW2:Next/Prev | SW3:Sel/Tab");
        lv_obj_set_style_text_color(s_ui.status_lbl, lv_color_hex(0x94A3B8), 0);
    }
}

/* --- Tab Builders --------------------------------------------------------- */

static void style_tab_page(lv_obj_t *tab)
{
    lv_obj_set_style_pad_all(tab, 6, 0);
    lv_obj_set_style_bg_color(tab, lv_color_hex(0x111827), 0);
    lv_obj_set_style_bg_opa(tab, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(tab, false);
}

static void build_tab_gauges(lv_obj_t *tab)
{
    style_tab_page(tab);

    const int32_t arc_top_y = ((int32_t)LVGL_PORT_VER_RES >= 480) ? 28 : 22;
    const int32_t bar_lbl_y = arc_top_y + UI_ARC_SIZE + (((int32_t)LVGL_PORT_VER_RES >= 480) ? 16 : 4);
    const int32_t bar_y     = bar_lbl_y + 20;
    const int32_t uptime_y  = bar_y + (((int32_t)LVGL_PORT_VER_RES >= 480) ? 30 : 20);
    const int32_t status_y  = uptime_y + (((int32_t)LVGL_PORT_VER_RES >= 480) ? 26 : 20);

    lv_obj_t *hdr = lv_label_create(tab);
    lv_label_set_text(hdr, "System Telemetry");
    lv_obj_set_style_text_color(hdr, lv_color_hex(0x94A3B8), 0);
    lv_obj_align(hdr, LV_ALIGN_TOP_LEFT, 4, 2);

    s_ui.hb_led = lv_led_create(tab);
    lv_obj_set_size(s_ui.hb_led, 14, 14);
    lv_led_set_color(s_ui.hb_led, lv_color_hex(0x22C55E));
    lv_obj_align(s_ui.hb_led, LV_ALIGN_TOP_RIGHT, -6, 3);

    /* Focusable Arc Gauge: touch-draggable OR +10% per SW3 press */
    s_ui.arc = lv_arc_create(tab);
    lv_obj_set_size(s_ui.arc, UI_ARC_SIZE, UI_ARC_SIZE);
    lv_arc_set_rotation(s_ui.arc, 135);
    lv_arc_set_bg_angles(s_ui.arc, 0, 270);
    lv_arc_set_range(s_ui.arc, 0, 100);
    lv_arc_set_value(s_ui.arc, 65);
    lv_obj_align(s_ui.arc, LV_ALIGN_TOP_MID, 0, arc_top_y);
    lv_obj_add_event_cb(s_ui.arc, arc_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(s_ui.arc, arc_or_slider_keypad_step_cb, LV_EVENT_CLICKED, NULL);
    add_focusable_item(0u, s_ui.arc);

    s_ui.arc_val_lbl = lv_label_create(s_ui.arc);
#if LV_FONT_MONTSERRAT_20
    lv_obj_set_style_text_font(s_ui.arc_val_lbl, &lv_font_montserrat_20, 0);
#endif
    lv_obj_set_style_text_color(s_ui.arc_val_lbl, lv_color_hex(0x38BDF8), 0);
    lv_obj_center(s_ui.arc_val_lbl);

    lv_obj_t *bar_caption = lv_label_create(tab);
    lv_label_set_text(bar_caption, "SPI1 Bus Load");
    lv_obj_set_style_text_color(bar_caption, lv_color_hex(0x94A3B8), 0);
    lv_obj_align(bar_caption, LV_ALIGN_TOP_LEFT, 6, bar_lbl_y);

    s_ui.bar = lv_bar_create(tab);
    lv_obj_set_size(s_ui.bar, UI_CONTENT_W, 14);
    lv_bar_set_range(s_ui.bar, 0, 100);
    lv_obj_align(s_ui.bar, LV_ALIGN_TOP_MID, 0, bar_y);

    s_ui.uptime_lbl = lv_label_create(tab);
    lv_label_set_text(s_ui.uptime_lbl, "Uptime  00:00:00");
    lv_obj_set_style_text_color(s_ui.uptime_lbl, lv_color_hex(0xE2E8F0), 0);
    lv_obj_align(s_ui.uptime_lbl, LV_ALIGN_TOP_LEFT, 6, uptime_y);

    s_ui.status_lbl = lv_label_create(tab);
    lv_label_set_text(s_ui.status_lbl, "SW2:Next/Prev | SW3:Sel/Tab");
    lv_obj_set_style_text_color(s_ui.status_lbl, lv_color_hex(0x94A3B8), 0);
    lv_obj_align(s_ui.status_lbl, LV_ALIGN_TOP_LEFT, 6, status_y);

    /* Bottom action row for quick SW2/SW3 navigation */
    lv_obj_t *btn_sweep = lv_button_create(tab);
    lv_obj_set_size(btn_sweep, UI_HALF_BTN_W, UI_BTN_H);
    lv_obj_align(btn_sweep, LV_ALIGN_TOP_LEFT, 4, UI_BOTTOM_Y);
    lv_obj_add_event_cb(btn_sweep, sweep_toggle_btn_cb, LV_EVENT_CLICKED, NULL);
    s_ui.btn_sweep_lbl = lv_label_create(btn_sweep);
    lv_label_set_text(s_ui.btn_sweep_lbl, "Sweep: AUTO");
    lv_obj_center(s_ui.btn_sweep_lbl);
    add_focusable_item(0u, btn_sweep);

    lv_obj_t *btn_next = lv_button_create(tab);
    lv_obj_set_size(btn_next, UI_HALF_BTN_W, UI_BTN_H);
    lv_obj_align(btn_next, LV_ALIGN_TOP_RIGHT, -4, UI_BOTTOM_Y);
    lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x0284C7), 0);
    lv_obj_add_event_cb(btn_next, next_tab_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *next_lbl = lv_label_create(btn_next);
    lv_label_set_text(next_lbl, "Controls ->");
    lv_obj_center(next_lbl);
    add_focusable_item(0u, btn_next);
}

static void build_tab_controls(lv_obj_t *tab)
{
    style_tab_page(tab);

    const int32_t r0_y = ((int32_t)LVGL_PORT_VER_RES >= 480) ? 68 : 54;
    const int32_t r1_y = r0_y + UI_ROW_STEP;
    const int32_t r2_y = r1_y + UI_ROW_STEP;
    const int32_t r3_y = r2_y + UI_ROW_STEP + 2;

    /* Slider: touch-draggable OR +10% per SW3 press */
    s_ui.slider_lbl = lv_label_create(tab);
    lv_label_set_text(s_ui.slider_lbl, "Output Level: 65%");
    lv_obj_set_style_text_color(s_ui.slider_lbl, lv_color_hex(0xE2E8F0), 0);
    lv_obj_align(s_ui.slider_lbl, LV_ALIGN_TOP_LEFT, 6, 4);

    s_ui.slider = lv_slider_create(tab);
    lv_obj_set_size(s_ui.slider, UI_CONTENT_W - 12, 14);
    lv_slider_set_range(s_ui.slider, 0, 100);
    lv_slider_set_value(s_ui.slider, 65, LV_ANIM_OFF);
    lv_obj_align(s_ui.slider, LV_ALIGN_TOP_MID, 0, 30);
    lv_obj_add_event_cb(s_ui.slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(s_ui.slider, arc_or_slider_keypad_step_cb, LV_EVENT_CLICKED, NULL);
    add_focusable_item(1u, s_ui.slider);

    /* Board LED0 Switch */
    lv_obj_t *led0_lbl = lv_label_create(tab);
    lv_label_set_text(led0_lbl, "Board LED0 (GPIO0)");
    lv_obj_align(led0_lbl, LV_ALIGN_TOP_LEFT, 6, r0_y);

    s_ui.sw_led0 = lv_switch_create(tab);
    lv_obj_set_size(s_ui.sw_led0, 46, 24);
    lv_obj_align(s_ui.sw_led0, LV_ALIGN_TOP_RIGHT, -6, r0_y - 4);
    lv_obj_add_event_cb(s_ui.sw_led0, led0_switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    add_focusable_item(1u, s_ui.sw_led0);

    /* Board LED1 Switch */
    lv_obj_t *led1_lbl = lv_label_create(tab);
    lv_label_set_text(led1_lbl, "Board LED1 (GPIO1)");
    lv_obj_align(led1_lbl, LV_ALIGN_TOP_LEFT, 6, r1_y);

    s_ui.sw_led1 = lv_switch_create(tab);
    lv_obj_set_size(s_ui.sw_led1, 46, 24);
    lv_obj_align(s_ui.sw_led1, LV_ALIGN_TOP_RIGHT, -6, r1_y - 4);
    lv_obj_add_event_cb(s_ui.sw_led1, led1_switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    add_focusable_item(1u, s_ui.sw_led1);

    /* Pause Auto-Sweep Switch */
    lv_obj_t *sweep_lbl = lv_label_create(tab);
    lv_label_set_text(sweep_lbl, "Pause Auto-Sweep");
    lv_obj_align(sweep_lbl, LV_ALIGN_TOP_LEFT, 6, r2_y);

    s_ui.sw_pause = lv_switch_create(tab);
    lv_obj_set_size(s_ui.sw_pause, 46, 24);
    lv_obj_align(s_ui.sw_pause, LV_ALIGN_TOP_RIGHT, -6, r2_y - 4);
    lv_obj_add_event_cb(s_ui.sw_pause, pause_switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    add_focusable_item(1u, s_ui.sw_pause);

    /* Fast Chart Rate Checkbox */
    s_ui.cb_fast = lv_checkbox_create(tab);
    lv_checkbox_set_text(s_ui.cb_fast, "Fast Chart (120 ms)");
    lv_obj_align(s_ui.cb_fast, LV_ALIGN_TOP_LEFT, 6, r3_y);
    lv_obj_add_event_cb(s_ui.cb_fast, fast_chart_cb_event, LV_EVENT_VALUE_CHANGED, NULL);
    add_focusable_item(1u, s_ui.cb_fast);

    /* Bottom Action Row: Reset Defaults & Next Tab */
    lv_obj_t *btn_rst = lv_button_create(tab);
    lv_obj_set_size(btn_rst, UI_HALF_BTN_W, UI_BTN_H);
    lv_obj_align(btn_rst, LV_ALIGN_TOP_LEFT, 4, UI_BOTTOM_Y);
    lv_obj_set_style_bg_color(btn_rst, lv_color_hex(0x475569), 0);
    lv_obj_add_event_cb(btn_rst, reset_defaults_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *rst_lbl = lv_label_create(btn_rst);
    lv_label_set_text(rst_lbl, "Defaults");
    lv_obj_center(rst_lbl);
    add_focusable_item(1u, btn_rst);

    lv_obj_t *btn_next = lv_button_create(tab);
    lv_obj_set_size(btn_next, UI_HALF_BTN_W, UI_BTN_H);
    lv_obj_align(btn_next, LV_ALIGN_TOP_RIGHT, -4, UI_BOTTOM_Y);
    lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x0284C7), 0);
    lv_obj_add_event_cb(btn_next, next_tab_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *next_lbl = lv_label_create(btn_next);
    lv_label_set_text(next_lbl, "Chart ->");
    lv_obj_center(next_lbl);
    add_focusable_item(1u, btn_next);
}

static void build_tab_chart(lv_obj_t *tab)
{
    style_tab_page(tab);

    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "Live Waveform (Ch1 / Ch2)");
    lv_obj_set_style_text_color(title, lv_color_hex(0x94A3B8), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 2);

    s_ui.chart = lv_chart_create(tab);
    lv_obj_set_size(s_ui.chart, UI_CONTENT_W, UI_CHART_H);
    lv_obj_align(s_ui.chart, LV_ALIGN_TOP_MID, 0, 24);
    lv_chart_set_type(s_ui.chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(s_ui.chart, CHART_POINTS);

    s_ui.ser_primary   = lv_chart_add_series(s_ui.chart, lv_color_hex(0x38BDF8), LV_CHART_AXIS_PRIMARY_Y);
    s_ui.ser_secondary = lv_chart_add_series(s_ui.chart, lv_color_hex(0x22C55E), LV_CHART_AXIS_PRIMARY_Y);

    for (uint32_t i = 0u; i < CHART_POINTS; ++i) {
        lv_chart_set_next_value(s_ui.chart, s_ui.ser_primary, 50);
        lv_chart_set_next_value(s_ui.chart, s_ui.ser_secondary, 50);
    }

    lv_obj_t *btn_clr = lv_button_create(tab);
    lv_obj_set_size(btn_clr, UI_HALF_BTN_W, UI_BTN_H);
    lv_obj_align(btn_clr, LV_ALIGN_TOP_LEFT, 4, UI_BOTTOM_Y);
    lv_obj_add_event_cb(btn_clr, chart_reset_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *clr_lbl = lv_label_create(btn_clr);
    lv_label_set_text(clr_lbl, "Clear");
    lv_obj_center(clr_lbl);
    add_focusable_item(2u, btn_clr);

    lv_obj_t *btn_next = lv_button_create(tab);
    lv_obj_set_size(btn_next, UI_HALF_BTN_W, UI_BTN_H);
    lv_obj_align(btn_next, LV_ALIGN_TOP_RIGHT, -4, UI_BOTTOM_Y);
    lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x0284C7), 0);
    lv_obj_add_event_cb(btn_next, next_tab_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *next_lbl = lv_label_create(btn_next);
    lv_label_set_text(next_lbl, "Gauges ->");
    lv_obj_center(next_lbl);
    add_focusable_item(2u, btn_next);
}

static void build_widgets_showcase(lv_display_t *disp)
{
    lv_style_init(&s_ui.focus_style);
    lv_style_set_outline_width(&s_ui.focus_style, 2);
    lv_style_set_outline_pad(&s_ui.focus_style, 2);
    lv_style_set_outline_color(&s_ui.focus_style, lv_color_hex(0x38BDF8));
    lv_style_set_outline_opa(&s_ui.focus_style, LV_OPA_COVER);

    lv_group_set_default(NULL);
    for (uint32_t i = 0u; i < TAB_COUNT; ++i) {
        s_ui.grp_tabs[i] = lv_group_create();
        lv_group_set_wrap(s_ui.grp_tabs[i], true);
    }

#if LVGL_PORT_USE_KEYPAD
    s_ui.keypad = lvgl_port_keypad_init(disp, s_ui.grp_tabs[0]);
#else
    (void)disp;
#endif

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F17), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    s_ui.tabview = lv_tabview_create(scr);
    lv_tabview_set_tab_bar_size(s_ui.tabview, UI_TAB_BAR_H);
    lv_obj_set_style_bg_color(s_ui.tabview, lv_color_hex(0x111827), 0);
    lv_obj_set_style_bg_opa(s_ui.tabview, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(s_ui.tabview, tabview_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *tab_gauges   = lv_tabview_add_tab(s_ui.tabview, "Gauges");
    lv_obj_t *tab_controls = lv_tabview_add_tab(s_ui.tabview, "Controls");
    lv_obj_t *tab_chart    = lv_tabview_add_tab(s_ui.tabview, "Chart");

    build_tab_gauges(tab_gauges);
    build_tab_controls(tab_controls);
    build_tab_chart(tab_chart);

    sync_setpoint_widgets(65);

    s_ui.telem_timer = lv_timer_create(telemetry_timer_cb, 350u, NULL);
    lv_timer_create(uptime_timer_cb, 1000u, NULL);
    lv_timer_create(input_monitor_timer_cb, 40u, NULL);
}

void lvgl_workbench_run(void)
{
    SCB->VTOR = (uint32_t)g_pfnVectors;
    __enable_irq();

    bsp_init();
    lvgl_port_hw_init();

#if defined(SF2_USE_DISPLAY_ILI9488)
    uart_print("\r\n[LVGL] Starting 09_lvgl_widgets_demo (AC320007 320x480 ILI9488 + maXTouch)...\r\n");
#else
    uart_print("\r\n[LVGL] Starting 09_lvgl_widgets_demo (Waveshare 240x320 HX8347D + XPT2046)...\r\n");
#endif
    uart_print("       SW2 (GPIO8): Tap = Next Item  | Hold 650ms = Prev Item\r\n");
    uart_print("       SW3 (GPIO9): Tap = Select/+10 | Hold 650ms = Next Tab\r\n");

    lv_init();
    lvgl_port_tick_init();
    lv_display_t *disp = lvgl_port_disp_init();

#if LVGL_PORT_USE_TOUCH
    (void)lvgl_port_indev_init(disp);
#endif

    build_widgets_showcase(disp);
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