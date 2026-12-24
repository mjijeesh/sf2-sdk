#ifndef LVGL_PORT_CONFIG_H
#define LVGL_PORT_CONFIG_H

#include "board_config.h"

//#define LVGL_PORT_BUF_LINES             20u
#define LVGL_PORT_BUF_LINES             16u
#define LVGL_PORT_COLOR_FORMAT          LV_COLOR_FORMAT_RGB565
#define LVGL_PORT_SWAP_RGB565_BYTES     1

/* Touch disabled for button-only demo */
#define LVGL_PORT_USE_TOUCH             0
#define LVGL_PORT_TOUCH_BOOT_CALIBRATE  0

/* Creative Board user buttons: SW2 (GPIO8) and SW3 (GPIO9); SW1 is Reset */
#define LVGL_PORT_USE_KEYPAD            1
#define LVGL_PORT_KEY_SW2_GPIO          BOARD_SW2_GPIO
#define LVGL_PORT_KEY_SW3_GPIO          BOARD_SW3_GPIO
#define LVGL_PORT_KEY_AUTO_POLARITY     1
#define LVGL_PORT_KEY_DEBOUNCE_MS       35u
#define LVGL_PORT_KEY_LONG_PRESS_MS     650u

#endif /* LVGL_PORT_CONFIG_H */