#ifndef __XPT2046_H
#define __XPT2046_H

#include "MacroAndConst.h"

void xpt2046_init(void);
uint16_t xpt2046_read_ad_value(uint8_t chCmd);
void xpt2046_read_xy(uint16_t *phwXpos, uint16_t *phwYpos);
bool xpt2046_twice_read_xy(uint16_t *phwXpos, uint16_t *phwYpos);

#endif /* __XPT2046_H */