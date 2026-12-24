#include "lvgl_port.h"

#if LVGL_PORT_USE_TOUCH
#if defined(SF2_USE_TOUCH_MAXTOUCH)
#include "maxtouch.h"
#else
#include "LIB_Config.h"
#include "Touch.h"
#endif

static int32_t s_last_x     = 0;
static int32_t s_last_y     = 0;
static bool    s_is_pressed = false;

static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;

#if defined(SF2_USE_TOUCH_MAXTOUCH)
    maxtouch_point_t pt;
    int rc = maxtouch_poll(&pt);
    if (rc > 0) {
        if (pt.pressed) {
            s_last_x     = (pt.x < LVGL_PORT_HOR_RES) ? (int32_t)pt.x : (int32_t)(LVGL_PORT_HOR_RES - 1u);
            s_last_y     = (pt.y < LVGL_PORT_VER_RES) ? (int32_t)pt.y : (int32_t)(LVGL_PORT_VER_RES - 1u);
            s_is_pressed = true;
        } else {
            s_is_pressed = false;
        }
    }
    data->state = s_is_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
#else
    tp_scan(0u);
    const tp_dev_t *tp = tp_get_dev();

    if ((tp->chStatus & TP_PRESS_DOWN) != 0u &&
        tp->hwXpos < LVGL_PORT_HOR_RES &&
        tp->hwYpos < LVGL_PORT_VER_RES) {
        s_last_x     = (int32_t)tp->hwXpos;
        s_last_y     = (int32_t)tp->hwYpos;
        s_is_pressed = true;
        data->state  = LV_INDEV_STATE_PRESSED;
    } else {
        s_is_pressed = false;
        data->state  = LV_INDEV_STATE_RELEASED;
    }
#endif

    data->point.x = s_last_x;
    data->point.y = s_last_y;
}

lv_indev_t *lvgl_port_indev_init(lv_display_t *disp)
{
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(indev, disp);
    lv_indev_set_read_cb(indev, touch_read_cb);
    return indev;
}

bool lvgl_port_get_touch_state(int32_t *x, int32_t *y)
{
    if (x != NULL) {
        *x = s_last_x;
    }
    if (y != NULL) {
        *y = s_last_y;
    }
    return s_is_pressed;
}
#endif /* LVGL_PORT_USE_TOUCH */


#if LVGL_PORT_USE_KEYPAD

#define KEY_QUEUE_SIZE  8u
#define KEY_QUEUE_MASK  (KEY_QUEUE_SIZE - 1u)

typedef struct {
    mss_gpio_id_t    gpio;
    uint8_t          sw_number;      /* 2 for SW2, 3 for SW3 */
    uint8_t          idle_level;     /* Resting pin state latched on init */
    uint8_t          integrator;     /* 0 .. LVGL_PORT_KEY_DEBOUNCE_MS */
    uint8_t          cooldown_ms;    /* Post-release lockout timer */
    uint16_t         hold_ms;        /* Active debounced hold duration */
    bool             stable_down;
    bool             long_fired;
    uint32_t         short_lv_key;   /* LV_KEY_NEXT or LV_KEY_ENTER */
    uint32_t         long_lv_key;    /* LV_KEY_PREV or 0 (app-handled) */
    lvgl_btn_event_t short_evt;
    lvgl_btn_event_t long_evt;
} debounced_btn_t;

static volatile bool     s_keypad_ready = false;
static debounced_btn_t   s_btns[2];

/* Lock-free single-producer (SysTick ISR) / single-consumer (main loop) queues */
static volatile uint32_t s_lv_key_q[KEY_QUEUE_SIZE];
static volatile uint8_t  s_lv_key_head = 0u;
static volatile uint8_t  s_lv_key_tail = 0u;

static volatile uint8_t  s_app_evt_q[KEY_QUEUE_SIZE];
static volatile uint8_t  s_app_evt_head = 0u;
static volatile uint8_t  s_app_evt_tail = 0u;

static void push_lv_key_isr(uint32_t lv_key)
{
    if (lv_key == 0u) {
        return;
    }
    uint8_t next = (uint8_t)((s_lv_key_head + 1u) & KEY_QUEUE_MASK);
    if (next != s_lv_key_tail) {
        s_lv_key_q[s_lv_key_head] = lv_key;
        s_lv_key_head = next;
    }
}

static void push_app_evt_isr(lvgl_btn_event_t evt)
{
    uint8_t next = (uint8_t)((s_app_evt_head + 1u) & KEY_QUEUE_MASK);
    if (next != s_app_evt_tail) {
        s_app_evt_q[s_app_evt_head] = (uint8_t)evt;
        s_app_evt_head = next;
    }
}

void lvgl_port_keypad_tick_1ms(void)
{
    if (!s_keypad_ready) {
        return;
    }

    uint32_t in = MSS_GPIO_get_inputs();

    for (uint8_t i = 0u; i < 2u; ++i) {
        debounced_btn_t *b = &s_btns[i];

        if (b->cooldown_ms > 0u) {
            b->cooldown_ms--;
        }

        uint8_t pin_val = (uint8_t)((in >> b->gpio) & 1u);
        bool raw_down   = (pin_val != b->idle_level);

        if (raw_down) {
            if (b->integrator < LVGL_PORT_KEY_DEBOUNCE_MS) {
                b->integrator++;
            }
            if (b->integrator >= LVGL_PORT_KEY_DEBOUNCE_MS &&
                !b->stable_down &&
                b->cooldown_ms == 0u) {
                b->stable_down = true;
                b->hold_ms     = 0u;
                b->long_fired  = false;
            }
        } else {
            if (b->integrator > 0u) {
                b->integrator--;
            }
            if (b->integrator == 0u && b->stable_down) {
                b->stable_down = false;
                b->cooldown_ms = LVGL_PORT_KEY_DEBOUNCE_MS;

                /* Short press fires cleanly on release if long press did not trigger */
                if (!b->long_fired) {
                    push_lv_key_isr(b->short_lv_key);
                    push_app_evt_isr(b->short_evt);
                }
                b->hold_ms = 0u;
            }
        }

        if (b->stable_down && !b->long_fired) {
            if (b->hold_ms < 60000u) {
                b->hold_ms++;
            }
            if (b->hold_ms >= LVGL_PORT_KEY_LONG_PRESS_MS) {
                b->long_fired = true;
                push_lv_key_isr(b->long_lv_key);
                push_app_evt_isr(b->long_evt);
            }
        }
    }
}

static void keypad_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    static bool     s_phase_pressed = false;
    static uint32_t s_active_key    = LV_KEY_NEXT;

    /* Complete each queued click with a clean 1-frame PRESSED -> 1-frame RELEASED pulse */
    if (s_phase_pressed) {
        data->key       = s_active_key;
        data->state     = LV_INDEV_STATE_RELEASED;
        s_phase_pressed = false;
        return;
    }

    if (s_lv_key_tail != s_lv_key_head) {
        s_active_key    = s_lv_key_q[s_lv_key_tail];
        s_lv_key_tail   = (uint8_t)((s_lv_key_tail + 1u) & KEY_QUEUE_MASK);
        s_phase_pressed = true;

        data->key   = s_active_key;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->key   = s_active_key;
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

lv_indev_t *lvgl_port_keypad_init(lv_display_t *disp, lv_group_t *group)
{
    s_keypad_ready = false;

    MSS_GPIO_config(LVGL_PORT_KEY_SW2_GPIO, MSS_GPIO_INPUT_MODE);
    MSS_GPIO_config(LVGL_PORT_KEY_SW3_GPIO, MSS_GPIO_INPUT_MODE);
    lvgl_port_delay_ms(2u);

    uint32_t in = MSS_GPIO_get_inputs();
#if LVGL_PORT_KEY_AUTO_POLARITY
    uint8_t sw2_idle = (uint8_t)((in >> LVGL_PORT_KEY_SW2_GPIO) & 1u);
    uint8_t sw3_idle = (uint8_t)((in >> LVGL_PORT_KEY_SW3_GPIO) & 1u);
#else
    uint8_t sw2_idle = LVGL_PORT_KEY_ACTIVE_LOW ? 1u : 0u;
    uint8_t sw3_idle = LVGL_PORT_KEY_ACTIVE_LOW ? 1u : 0u;
    (void)in;
#endif

    /* SW2 (MSS_GPIO_8): Short = Next Item, Long = Previous Item */
    s_btns[0] = (debounced_btn_t){
        .gpio         = LVGL_PORT_KEY_SW2_GPIO,
        .sw_number    = 2u,
        .idle_level   = sw2_idle,
        .short_lv_key = (uint32_t)LV_KEY_NEXT,
        .long_lv_key  = (uint32_t)LV_KEY_PREV,
        .short_evt    = LVGL_BTN_EVT_SW2_SHORT,
        .long_evt     = LVGL_BTN_EVT_SW2_LONG
    };

    /* SW3 (MSS_GPIO_9): Short = Select/Toggle, Long = App Action (Switch Tab) */
    s_btns[1] = (debounced_btn_t){
        .gpio         = LVGL_PORT_KEY_SW3_GPIO,
        .sw_number    = 3u,
        .idle_level   = sw3_idle,
        .short_lv_key = (uint32_t)LV_KEY_ENTER,
        .long_lv_key  = 0u,
        .short_evt    = LVGL_BTN_EVT_SW3_SHORT,
        .long_evt     = LVGL_BTN_EVT_SW3_LONG
    };

    s_lv_key_head  = s_lv_key_tail  = 0u;
    s_app_evt_head = s_app_evt_tail = 0u;
    s_keypad_ready = true;

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_display(indev, disp);
    lv_indev_set_read_cb(indev, keypad_read_cb);

    if (group != NULL) {
        lv_indev_set_group(indev, group);
    }
    return indev;
}

lvgl_btn_event_t lvgl_port_keypad_pop_event(void)
{
    if (s_app_evt_tail == s_app_evt_head) {
        return LVGL_BTN_EVT_NONE;
    }
    lvgl_btn_event_t evt = (lvgl_btn_event_t)s_app_evt_q[s_app_evt_tail];
    s_app_evt_tail = (uint8_t)((s_app_evt_tail + 1u) & KEY_QUEUE_MASK);
    return evt;
}

bool lvgl_port_keypad_is_holding(uint8_t *sw_num, uint32_t *held_ms)
{
    for (uint8_t i = 0u; i < 2u; ++i) {
        if (s_btns[i].stable_down) {
            if (sw_num != NULL) {
                *sw_num = s_btns[i].sw_number;
            }
            if (held_ms != NULL) {
                *held_ms = s_btns[i].hold_ms;
            }
            return true;
        }
    }
    return false;
}

void lvgl_port_keypad_get_idle_levels(uint8_t *sw2_idle, uint8_t *sw3_idle)
{
    if (sw2_idle != NULL) {
        *sw2_idle = s_btns[0].idle_level;
    }
    if (sw3_idle != NULL) {
        *sw3_idle = s_btns[1].idle_level;
    }
}
#endif /* LVGL_PORT_USE_KEYPAD */