/*
 * software_timer.c
 *
 * Multi-channel software timer updated every 10 ms by timerRun().
 */

#include "software_timer.h"

uint8_t timer_flag[MAX_TIMERS] = { 0 };
static uint32_t timer_counter[MAX_TIMERS] = { 0 };

void setTimer(uint8_t index, uint32_t duration_ms) {
    if (index >= MAX_TIMERS) {
        return;
    }

    if (duration_ms == 0U) {
        timer_counter[index] = 0U;
        timer_flag[index]    = 1U;
        return;
    }

    uint32_t ticks = duration_ms / TIMER_TICK_MS;
    if (ticks == 0U) {
        ticks = 1U;
    }

    timer_counter[index] = ticks;
    timer_flag[index]    = 0U;
}

void clearTimer(uint8_t index) {
    if (index >= MAX_TIMERS) {
        return;
    }

    timer_counter[index] = 0U;
    timer_flag[index]    = 0U;
}

void timerRun(void) {
    for (uint8_t i = 0U; i < MAX_TIMERS; i++) {
        if (timer_counter[i] > 0U) {
            timer_counter[i]--;
            if (timer_counter[i] == 0U) {
                timer_flag[i] = 1U;
            }
        }
    }
}
