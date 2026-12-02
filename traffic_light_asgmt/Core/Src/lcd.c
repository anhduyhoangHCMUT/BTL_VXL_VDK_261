/*
 * lcd.c
 *
 * I2C 16x2 LCD driver (PCF8574 / PCF8574A 4-bit mode).
 * Supports auto-detecting common backpack addresses (0x27, 0x3F, 0x20..0x26)
 * and uses the strict HD44780 datasheet nibble-by-nibble 4-bit init sequence.
 */

#include "lcd.h"
#include "main.h"
#include <stddef.h>

extern I2C_HandleTypeDef hi2c1;

#define LCD_I2C_TIMEOUT_MS 50U

static uint16_t s_lcd_addr = SLAVE_ADDRESS_LCD;

static void lcd_send_nibble(uint8_t nibble_hi) {
    uint8_t data_t[2];
    data_t[0] = (uint8_t)(nibble_hi & 0xF0U) | 0x0CU; /* en=1, rs=0, bl=1 */
    data_t[1] = (uint8_t)(nibble_hi & 0xF0U) | 0x08U; /* en=0, rs=0, bl=1 */
    HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, data_t, 2U, LCD_I2C_TIMEOUT_MS);
}

static void lcd_detect_address(void) {
    static const uint8_t candidates[] = {
        0x27U, 0x3FU, 0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U
    };
    for (uint8_t i = 0U; i < (uint8_t)(sizeof(candidates) / sizeof(candidates[0])); i++) {
        uint16_t addr = (uint16_t)((uint16_t)candidates[i] << 1);
        if (HAL_I2C_IsDeviceReady(&hi2c1, addr, 2U, 20U) == HAL_OK) {
            s_lcd_addr = addr;
            return;
        }
    }
    s_lcd_addr = SLAVE_ADDRESS_LCD;
}

void lcd_send_cmd(char cmd) {
    uint8_t data_u = (uint8_t)(cmd & 0xF0);
    uint8_t data_l = (uint8_t)((cmd << 4) & 0xF0);
    uint8_t data_t[4];

    data_t[0] = data_u | 0x0CU; /* en=1, rs=0, bl=1 */
    data_t[1] = data_u | 0x08U; /* en=0, rs=0, bl=1 */
    data_t[2] = data_l | 0x0CU; /* en=1, rs=0, bl=1 */
    data_t[3] = data_l | 0x08U; /* en=0, rs=0, bl=1 */

    HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, data_t, 4U, LCD_I2C_TIMEOUT_MS);
}

void lcd_send_data(char data) {
    uint8_t data_u = (uint8_t)(data & 0xF0);
    uint8_t data_l = (uint8_t)((data << 4) & 0xF0);
    uint8_t data_t[4];

    data_t[0] = data_u | 0x0DU; /* en=1, rs=1, bl=1 */
    data_t[1] = data_u | 0x09U; /* en=0, rs=1, bl=1 */
    data_t[2] = data_l | 0x0DU; /* en=1, rs=1, bl=1 */
    data_t[3] = data_l | 0x09U; /* en=0, rs=1, bl=1 */

    HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, data_t, 4U, LCD_I2C_TIMEOUT_MS);
}

void lcd_init(void) {
    /* Wait for LCD power-on (>40 ms) and detect PCF8574 address */
    HAL_Delay(50);
    lcd_detect_address();

    /* Strict HD44780 4-bit initialization sequence (datasheet Fig. 24) */
    lcd_send_nibble(0x30U);
    HAL_Delay(5);
    lcd_send_nibble(0x30U);
    HAL_Delay(2);
    lcd_send_nibble(0x30U);
    HAL_Delay(2);
    lcd_send_nibble(0x20U); /* Switch to 4-bit mode */
    HAL_Delay(2);

    lcd_send_cmd(0x28); /* 4-bit, 2 lines, 5x8 font */
    HAL_Delay(5);
    lcd_send_cmd(0x08); /* display off */
    HAL_Delay(5);
    lcd_send_cmd(0x01); /* clear display */
    HAL_Delay(5);
    lcd_send_cmd(0x06); /* entry mode: increment cursor */
    HAL_Delay(5);
    lcd_send_cmd(0x0C); /* display on, cursor off */
    HAL_Delay(5);
    lcd_send_cmd(0x80); /* DDRAM address 0 */
    HAL_Delay(2);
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
