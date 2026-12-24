#ifndef MAXTOUCH_H
#define MAXTOUCH_H

#include <stdint.h>

/* Touch coordinate orientation flags (sensor -> 320x480 portrait display) */
#define MAXTOUCH_ORIENT_SWAP_XY     (1U << 0)
#define MAXTOUCH_ORIENT_INVERT_X    (1U << 1)
#define MAXTOUCH_ORIENT_INVERT_Y    (1U << 2)

typedef struct {
    uint8_t  pressed;
    uint16_t x;
    uint16_t y;
    uint8_t  id;
} maxtouch_point_t;

typedef struct {
    uint16_t raw_x;
    uint16_t raw_y;
    uint16_t x_max;
    uint16_t y_max;
    uint8_t  t100_cfg1;
    uint8_t  orient_flags;
} maxtouch_diag_t;

int     maxtouch_init(uint8_t i2c_addr);
int     maxtouch_poll(maxtouch_point_t *point); /* returns 1 if valid point, 0 if none, <0 on error */

/* Runtime orientation helpers for matching Portrait / Landscape LCD modes */
void    maxtouch_set_orientation(uint8_t flags);
uint8_t maxtouch_get_orientation(void);
void    maxtouch_get_diag(maxtouch_diag_t *diag);

#endif /* MAXTOUCH_H */
