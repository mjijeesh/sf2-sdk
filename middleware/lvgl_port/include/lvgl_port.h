#ifndef SF2_LVGL_PORT_H
#define SF2_LVGL_PORT_H

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"
#include "board_config.h"
#include "mss_gpio.h"
#include "lvgl_port_config.h"

#ifndef LVGL_PORT_BUF_LINES
#define LVGL_PORT_BUF_LINES             20u
#endif

#ifndef LVGL_PORT_COLOR_FORMAT
#define LVGL_PORT_COLOR_FORMAT          LV_COLOR_FORMAT_RGB565
#endif

#ifndef LVGL_PORT_SWAP_RGB565_BYTES
#define LVGL_PORT_SWAP_RGB565_BYTES     1
#endif

#ifndef LVGL_PORT_USE_TOUCH
#define LVGL_PORT_USE_TOUCH             0
#endif

#ifndef LVGL_PORT_TOUCH_BOOT_CALIBRATE
#define LVGL_PORT_TOUCH_BOOT_CALIBRATE  0
#endif

#ifndef LVGL_PORT_USE_KEYPAD
#define LVGL_PORT_USE_KEYPAD            0
#endif

/* Creative Board defaults: SW2 = MSS_GPIO_8 (Navigate), SW3 = MSS_GPIO_9 (Select) */
#ifndef LVGL_PORT_KEY_SW2_GPIO
#ifdef BOARD_SW2_GPIO
#define LVGL_PORT_KEY_SW2_GPIO          BOARD_SW2_GPIO
#else
#define LVGL_PORT_KEY_SW2_GPIO          MSS_GPIO_8
#endif
#endif

#ifndef LVGL_PORT_KEY_SW3_GPIO
#ifdef BOARD_SW3_GPIO
#define LVGL_PORT_KEY_SW3_GPIO          BOARD_SW3_GPIO
#else
#define LVGL_PORT_KEY_SW3_GPIO          MSS_GPIO_9
#endif
#endif

/* Auto-latch idle pin polarity on boot (1 = auto, 0 = use LVGL_PORT_KEY_ACTIVE_LOW) */
#ifndef LVGL_PORT_KEY_AUTO_POLARITY
#define LVGL_PORT_KEY_AUTO_POLARITY     1
#endif

#ifndef LVGL_PORT_KEY_ACTIVE_LOW
#define LVGL_PORT_KEY_ACTIVE_LOW        1
#endif

#ifndef LVGL_PORT_KEY_DEBOUNCE_MS
#define LVGL_PORT_KEY_DEBOUNCE_MS       35u
#endif

#ifndef LVGL_PORT_KEY_LONG_PRESS_MS
#define LVGL_PORT_KEY_LONG_PRESS_MS     650u
#endif

/* Backward compatibility for 09_lvgl_widgets_demo */
#ifndef LVGL_WORKBENCH_ENABLE_TOUCH
#define LVGL_WORKBENCH_ENABLE_TOUCH     LVGL_PORT_USE_TOUCH
#endif
#ifndef LVGL_RUN_BOOT_CALIBRATION
#define LVGL_RUN_BOOT_CALIBRATION       LVGL_PORT_TOUCH_BOOT_CALIBRATE
#endif

typedef enum {
    LVGL_BTN_EVT_NONE = 0,
    LVGL_BTN_EVT_SW2_SHORT, /* Dispatched to LVGL group as LV_KEY_NEXT  */
    LVGL_BTN_EVT_SW2_LONG,  /* Dispatched to LVGL group as LV_KEY_PREV  */
    LVGL_BTN_EVT_SW3_SHORT, /* Dispatched to LVGL group as LV_KEY_ENTER */
    LVGL_BTN_EVT_SW3_LONG   /* Popped by app for secondary/page action  */
} lvgl_btn_event_t;


#if defined(SF2_USE_DISPLAY_ILI9488)
#include "ac320007_config.h"
#define LVGL_PORT_HOR_RES               AC320007_LCD_WIDTH
#define LVGL_PORT_VER_RES               AC320007_LCD_HEIGHT
#else
#define LVGL_PORT_HOR_RES               240u
#define LVGL_PORT_VER_RES               320u
#endif

void          lvgl_port_hw_init(void);
void          lvgl_port_delay_ms(uint32_t ms);
void          lvgl_port_fault_banner(const char *msg);


void          lvgl_port_tick_init(void);
lv_display_t *lvgl_port_disp_init(void);

#if LVGL_PORT_USE_TOUCH
lv_indev_t   *lvgl_port_indev_init(lv_display_t *disp);
bool          lvgl_port_get_touch_state(int32_t *x, int32_t *y);
#endif

#if LVGL_PORT_USE_KEYPAD
void             lvgl_port_keypad_tick_1ms(void);
lv_indev_t      *lvgl_port_keypad_init(lv_display_t *disp, lv_group_t *group);
lvgl_btn_event_t lvgl_port_keypad_pop_event(void);
bool             lvgl_port_keypad_is_holding(uint8_t *sw_num, uint32_t *held_ms);
void             lvgl_port_keypad_get_idle_levels(uint8_t *sw2_idle, uint8_t *sw3_idle);
#endif

#endif /* SF2_LVGL_PORT_H */