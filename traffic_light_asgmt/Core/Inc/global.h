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

/* DHT20 sensor readings (fixed-point x10: 25.3 C -> 253, 60.5 %RH -> 605) */
extern int16_t  g_temperature_x10;
extern uint16_t g_humidity_x10;
extern uint8_t  g_dht20_valid;

#endif /* INC_GLOBAL_H_ */
