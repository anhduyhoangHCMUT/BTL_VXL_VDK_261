/*
 * software_timer.h
 *
 * Multi-channel software timer driven by a 10 ms scheduler task (Step 5).
 */

#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define TIMER_TICK_MS      10U

#define TIMER_AUTO_PHASE   0U
#define TIMER_AUTO_1S      1U
#define TIMER_MANUAL_SAFE  2U
#define MAX_TIMERS         4U

extern uint8_t timer_flag[MAX_TIMERS];

void setTimer(uint8_t index, uint32_t duration_ms);
void clearTimer(uint8_t index);
void timerRun(void);

#endif /* INC_SOFTWARE_TIMER_H_ */
