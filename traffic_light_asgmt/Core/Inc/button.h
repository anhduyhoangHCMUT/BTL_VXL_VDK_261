/*
 * button.h
 *
 * 4-button debounce, long-press, and auto-repeat driver (Step 5).
 * Designed to be polled every 10 ms by button_read_task().
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>

#define BTN_MODE      0U
#define BTN_INC       1U
#define BTN_DEC       2U
#define BTN_SET       3U
#define BUTTON_COUNT  4U

<<<<<<< Updated upstream
void button_read_task(void);
=======
void button_init(void);
void button_reading(void);
>>>>>>> Stashed changes
uint8_t isButtonPressed(uint8_t index);
uint8_t isButtonLongPressed(uint8_t index);
uint8_t isButtonHold(uint8_t index);
void button_clear_all(void);

#endif /* INC_BUTTON_H_ */
