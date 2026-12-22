#ifndef _USE_DELAY_H
#define _USE_DELAY_H

#include "m2sxxx.h"

extern void delay_init(uint32_t wSystemCoreClock);
extern void delay_us(uint32_t wMicro);
extern void delay_ms(uint32_t hwMill);

#endif /* _USE_DELAY_H */