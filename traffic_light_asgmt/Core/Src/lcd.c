/*
 * lcd.c
 *
 * I2C 16x2 LCD driver (PCF8574 4-bit mode) with auto-address detection (0x27 / 0x3F)
 * and automatic I2C1 bus recovery on error/busy.
 */

#include "lcd.h"
#include "main.h"
#include <stddef.h>

extern I2C_HandleTypeDef hi2c1;

#define LCD_I2C_TIMEOUT_MS  20U
#define LCD_ADDR_ALT        (0x3FU << 1)

static uint16_t s_lcd_addr = SLAVE_ADDRESS_LCD;

static void lcd_i2c_recover(void) {
    HAL_I2C_DeInit(&hi2c1);
    HAL_I2C_Init(&hi2c1);
}

static void lcd_i2c_write4(uint8_t *data_t) {
    if (HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, data_t, 4U, LCD_I2C_TIMEOUT_MS) != HAL_OK) {
        lcd_i2c_recover();
        HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, data_t, 4U, LCD_I2C_TIMEOUT_MS);
    }
}

void lcd_send_cmd(char cmd) {
    uint8_t data_u = (uint8_t)(cmd & 0xF0);
    uint8_t data_l = (uint8_t)((cmd << 4) & 0xF0);
    uint8_t data_t[4];

    data_t[0] = data_u | 0x0CU; /* en=1, rs=0, bl=1 */
    data_t[1] = data_u | 0x08U; /* en=0, rs=0, bl=1 */
    data_t[2] = data_l | 0x0CU; /* en=1, rs=0, bl=1 */
    data_t[3] = data_l | 0x08U; /* en=0, rs=0, bl=1 */

    lcd_i2c_write4(data_t);
}

void lcd_send_data(char data) {
    uint8_t data_u = (uint8_t)(data & 0xF0);
    uint8_t data_l = (uint8_t)((data << 4) & 0xF0);
    uint8_t data_t[4];

    data_t[0] = data_u | 0x0DU; /* en=1, rs=1, bl=1 */
    data_t[1] = data_u | 0x09U; /* en=0, rs=1, bl=1 */
    data_t[2] = data_l | 0x0DU; /* en=1, rs=1, bl=1 */
    data_t[3] = data_l | 0x09U; /* en=0, rs=1, bl=1 */

    lcd_i2c_write4(data_t);
}

void lcd_init(void) {
    /* Initialization runs once before scheduler loop */
    HAL_Delay(50);

    if (HAL_I2C_IsDeviceReady(&hi2c1, SLAVE_ADDRESS_LCD, 2U, 20U) == HAL_OK) {
        s_lcd_addr = SLAVE_ADDRESS_LCD;
    } else if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_ALT, 2U, 20U) == HAL_OK) {
        s_lcd_addr = LCD_ADDR_ALT;
    }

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
    if (str == NULL) {
        return;
    }
    while (*str != '\0') {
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
