#ifndef __TOUCH_H_
#define __TOUCH_H_

#include "MacroAndConst.h"

#define TP_PRESS_DOWN           0x80u
#define TP_PRESSED              0x40u

typedef struct {
    uint16_t hwXpos0;
    uint16_t hwYpos0;
    uint16_t hwXpos;
    uint16_t hwYpos;
    uint8_t  chStatus;
    uint8_t  chType;    /* bit 0: 0 = normal XY, 1 = swapped XY */
    int16_t  iXoff;
    int16_t  iYoff;
    float    fXfac;
    float    fYfac;
} tp_dev_t;

void    tp_init(void);
uint8_t tp_scan(uint8_t chCoordType);
void    tp_adjust(void);
void    tp_dialog(void);
void    tp_draw_board(void);
const tp_dev_t *tp_get_dev(void);

#endif /* __TOUCH_H_ */