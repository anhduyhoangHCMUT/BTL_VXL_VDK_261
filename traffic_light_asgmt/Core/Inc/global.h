/*
 * global.h
 *
 * Shared types and variables for the traffic light system.
 * Intentionally does NOT include main.h / HAL so fsm_*.c stays hardware-independent.
 */

#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

typedef enum {
    RED = 0,
    YELLOW,
    GREEN,
    OFF
} Color_t;

#endif /* INC_GLOBAL_H_ */
