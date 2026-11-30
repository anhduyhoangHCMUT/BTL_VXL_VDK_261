/*
 * lcd.h
 *
 * I2C 16x2 LCD driver (PCF8574 4-bit mode, Step 5).
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "stm32f1xx_hal.h"
#include <stdint.h>

extern I2C_HandleTypeDef hi2c1;

#define SLAVE_ADDRESS_LCD (0x27 << 1)

void lcd_init(void);
void lcd_send_cmd(char cmd);
void lcd_send_data(char data);
void lcd_send_string(const char *str);
void lcd_clear_display(void);
void lcd_goto_XY(int row, int col);
void lcd_send_number(uint8_t num);
void lcd_send_number_2d(uint8_t num);

#endif /* INC_LCD_H_ */
