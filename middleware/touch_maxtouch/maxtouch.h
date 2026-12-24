#ifndef MAXTOUCH_H
#define MAXTOUCH_H

#include <stdint.h>

typedef struct {
    uint8_t  pressed;
    uint16_t x;
    uint16_t y;
    uint8_t  id;
} maxtouch_point_t;

int maxtouch_init(uint8_t i2c_addr);
int maxtouch_poll(maxtouch_point_t *point); /* returns 1 if valid point, 0 if none, <0 on error */

#endif /* MAXTOUCH_H */