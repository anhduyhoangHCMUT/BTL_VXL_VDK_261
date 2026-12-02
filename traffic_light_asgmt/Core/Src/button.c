/*
 * button.c
 *
 * 4-button Sub-FSM (10 ms task period):
 *   BTN_RELEASED -> BTN_DEBOUNCE (3 samples = 30 ms)
 *                -> BTN_PRESSED  (pressed_flag = 1; hold >= 500 ms)
 *                -> BTN_HOLD     (long_pressed_flag = 1; hold_flag every 200 ms)
 */

#include "button.h"
#include "main.h"

#define DEBOUNCE_SAMPLES      3U    /* 3 x 10 ms = 30 ms */
#define LONG_PRESS_TICKS      50U   /* 50 x 10 ms = 500 ms */
#define HOLD_REPEAT_TICKS     20U   /* 20 x 10 ms = 200 ms */

typedef enum {
    BTN_RELEASED = 0,
    BTN_DEBOUNCE,
    BTN_PRESSED,
    BTN_HOLD
} ButtonState_t;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} ButtonPin_t;

static const ButtonPin_t s_btn_pins[BUTTON_COUNT] = {
    { BTN_1_GPIO_Port, BTN_1_Pin }, /* D7  (PA8) */
    { BTN_2_GPIO_Port, BTN_2_Pin }, /* D8  (PA9) */
    { BTN_3_GPIO_Port, BTN_3_Pin }, /* D9  (PC7) */
    { BTN_4_GPIO_Port, BTN_4_Pin }  /* D10 (PB6) */
};

static GPIO_PinState s_idle_state[BUTTON_COUNT]        = { GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET };
static ButtonState_t s_state[BUTTON_COUNT]             = { BTN_RELEASED };
static uint8_t       s_cnt_debounce[BUTTON_COUNT]      = { 0 };
static uint16_t      s_cnt_hold[BUTTON_COUNT]          = { 0 };

static uint8_t       s_pressed_flag[BUTTON_COUNT]      = { 0 };
static uint8_t       s_long_pressed_flag[BUTTON_COUNT] = { 0 };
static uint8_t       s_hold_flag[BUTTON_COUNT]         = { 0 };

void button_init(void) {
    /* Capture each button's unpressed logic level (supports both active-LOW & active-HIGH modules) */
    for (uint8_t i = 0U; i < BUTTON_COUNT; i++) {
        s_idle_state[i]        = HAL_GPIO_ReadPin(s_btn_pins[i].port, s_btn_pins[i].pin);
        s_state[i]             = BTN_RELEASED;
        s_cnt_debounce[i]      = 0U;
        s_cnt_hold[i]          = 0U;
        s_pressed_flag[i]      = 0U;
        s_long_pressed_flag[i] = 0U;
        s_hold_flag[i]         = 0U;
    }
}

void button_reading(void) {
    for (uint8_t i = 0U; i < BUTTON_COUNT; i++) {
        uint8_t active = (HAL_GPIO_ReadPin(s_btn_pins[i].port, s_btn_pins[i].pin) != s_idle_state[i]) ? 1U : 0U;

        switch (s_state[i]) {
        case BTN_RELEASED:
            s_cnt_debounce[i] = 0U;
            s_cnt_hold[i]     = 0U;
            if (active) {
                s_cnt_debounce[i] = 1U;
                s_state[i]        = BTN_DEBOUNCE;
            }
            break;

        case BTN_DEBOUNCE:
            if (!active) {
                s_cnt_debounce[i] = 0U;
                s_state[i]        = BTN_RELEASED;
            } else {
                s_cnt_debounce[i]++;
                if (s_cnt_debounce[i] >= DEBOUNCE_SAMPLES) {
                    s_state[i]        = BTN_PRESSED;
                    s_cnt_hold[i]     = 0U;
                    s_pressed_flag[i] = 1U;
                }
            }
            break;

        case BTN_PRESSED:
            if (!active) {
                s_cnt_hold[i] = 0U;
                s_state[i]    = BTN_RELEASED;
            } else {
                s_cnt_hold[i]++;
                if (s_cnt_hold[i] >= LONG_PRESS_TICKS) {
                    s_state[i]             = BTN_HOLD;
                    s_cnt_hold[i]          = 0U;
                    s_long_pressed_flag[i] = 1U;
                }
            }
            break;

        case BTN_HOLD:
            if (!active) {
                s_cnt_hold[i] = 0U;
                s_state[i]    = BTN_RELEASED;
            } else {
                s_cnt_hold[i]++;
                if (s_cnt_hold[i] >= HOLD_REPEAT_TICKS) {
                    s_cnt_hold[i]  = 0U;
                    s_hold_flag[i] = 1U;
                }
            }
            break;

        default:
            s_state[i] = BTN_RELEASED;
            break;
        }
    }
}

uint8_t isButtonPressed(uint8_t index) {
    if (index >= BUTTON_COUNT) {
        return 0U;
    }
    if (s_pressed_flag[index]) {
        s_pressed_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t isButtonLongPressed(uint8_t index) {
    if (index >= BUTTON_COUNT) {
        return 0U;
    }
    if (s_long_pressed_flag[index]) {
        s_long_pressed_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t isButtonHold(uint8_t index) {
    if (index >= BUTTON_COUNT) {
        return 0U;
    }
    if (s_hold_flag[index]) {
        s_hold_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t isButtonDown(uint8_t index) {
    if (index >= BUTTON_COUNT) {
        return 0U;
    }
    return (s_state[index] == BTN_PRESSED || s_state[index] == BTN_HOLD) ? 1U : 0U;
}

void button_clear_all(void) {
    for (uint8_t i = 0U; i < BUTTON_COUNT; i++) {
        s_pressed_flag[i]      = 0U;
        s_long_pressed_flag[i] = 0U;
        s_hold_flag[i]         = 0U;
    }
}
