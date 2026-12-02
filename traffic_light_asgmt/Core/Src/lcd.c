/*
 * lcd.c
 *
 * I2C 16x2 LCD driver (PCF8574 4-bit mode).
 */

#include "lcd.h"
#include "main.h"
#include <stddef.h>

extern I2C_HandleTypeDef hi2c1;

#define LCD_I2C_TIMEOUT_MS 15U

void lcd_send_cmd(char cmd) {
    char data_u = (cmd & 0xF0);
    char data_l = ((cmd << 4) & 0xF0);
    uint8_t data_t[4];

    data_t[0] = (uint8_t)(data_u | 0x0C); /* en=1, rs=0 */
    data_t[1] = (uint8_t)(data_u | 0x08); /* en=0, rs=0 */
    data_t[2] = (uint8_t)(data_l | 0x0C); /* en=1, rs=0 */
    data_t[3] = (uint8_t)(data_l | 0x08); /* en=0, rs=0 */

    HAL_I2C_Master_Transmit(&hi2c1, SLAVE_ADDRESS_LCD, data_t, 4, LCD_I2C_TIMEOUT_MS);
}

void lcd_send_data(char data) {
    char data_u = (data & 0xF0);
    char data_l = ((data << 4) & 0xF0);
    uint8_t data_t[4];

    data_t[0] = (uint8_t)(data_u | 0x0D); /* en=1, rs=1 */
    data_t[1] = (uint8_t)(data_u | 0x09); /* en=0, rs=1 */
    data_t[2] = (uint8_t)(data_l | 0x0D); /* en=1, rs=1 */
    data_t[3] = (uint8_t)(data_l | 0x09); /* en=0, rs=1 */

    HAL_I2C_Master_Transmit(&hi2c1, SLAVE_ADDRESS_LCD, data_t, 4, LCD_I2C_TIMEOUT_MS);
}

void lcd_init(void) {
    /* Initialization runs once before scheduler loop */
    HAL_Delay(50);
    lcd_send_cmd(0x33); /* 4-bit interface init */
    HAL_Delay(5);
    lcd_send_cmd(0x32);
    HAL_Delay(5);
    lcd_send_cmd(0x28); /* 4-bit, 2 lines, 5x8 font */
    HAL_Delay(5);
    lcd_send_cmd(0x01); /* clear display */
    HAL_Delay(5);
    lcd_send_cmd(0x06); /* entry mode: increment cursor */
    HAL_Delay(5);
    lcd_send_cmd(0x0C); /* display on, cursor off */
    HAL_Delay(5);
    lcd_send_cmd(0x02); /* return home */
    HAL_Delay(5);
    lcd_send_cmd(0x80);
}

void lcd_send_string(const char *str) {
    if (str == NULL) return;
    while (*str) {
        lcd_send_data(*str++);
    }
}

void lcd_clear_display(void) {
    lcd_send_cmd(0x01);
}

void lcd_goto_XY(int row, int col) {
    uint8_t pos_addr = (row == 1) ? (uint8_t)(0xC0 + col) : (uint8_t)(0x80 + col);
    lcd_send_cmd((char)pos_addr);
}

void lcd_send_number(uint8_t num) {
    if (num < 10U) {
        lcd_send_data((char)(num + '0'));
    } else {
        lcd_send_data((char)((num / 10U) + '0'));
        lcd_send_data((char)((num % 10U) + '0'));
    }
}

void lcd_send_number_2d(uint8_t num) {
    if (num > 99U) {
        num = 99U;
    }
    lcd_send_data((char)((num / 10U) + '0'));
    lcd_send_data((char)((num % 10U) + '0'));
}
