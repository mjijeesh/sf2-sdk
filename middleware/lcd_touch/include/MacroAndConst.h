#ifndef _USE_MACRO_AND_CONST_H_
#define _USE_MACRO_AND_CONST_H_

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX(a, b)  (((a) > (b)) ? (a) : (b))
#define MIN(a, b)  (((a) < (b)) ? (a) : (b))
#define BIT(__N)   ((uint8_t)(1u << (__N)))

#endif /* _USE_MACRO_AND_CONST_H_ */