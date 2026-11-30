/*
 * traffic_light.h
 *
 * Hardware abstraction layer for 2-road traffic light modules (Step 5).
 */

#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>
#include "global.h"

void traffic_set(uint8_t road, Color_t color);

#endif /* INC_TRAFFIC_LIGHT_H_ */
