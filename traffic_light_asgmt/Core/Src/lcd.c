/*
 * lcd.c
 *
 * I2C 16x2 LCD driver supporting:
 *   1. PCF8574 / PCF8574A 4-bit backpack (0x27, 0x3F, 0x20..0x26)
 *   2. Grove 16x2 LCD / AiP31068 / JHD1802 (0x3E, 8-bit I2C protocol)
 *
 * LED_PC9 is turned ON when an LCD I2C ACK is detected at startup.
 */

#include "lcd.h"
#include "main.h"
#include <stddef.h>

extern I2C_HandleTypeDef hi2c1;

#define LCD_I2C_TIMEOUT_MS 50U
#define LCD_ADDR_GROVE     (0x3EU << 1)

typedef enum {
    LCD_PROTO_PCF8574 = 0,
    LCD_PROTO_GROVE_3E
} LcdProto_t;

static uint16_t   s_lcd_addr  = SLAVE_ADDRESS_LCD;
static LcdProto_t s_lcd_proto = LCD_PROTO_PCF8574;

static void lcd_send_nibble(uint8_t nibble_hi) {
    uint8_t data_t[2];
    data_t[0] = (uint8_t)(nibble_hi & 0xF0U) | 0x0CU; /* en=1, rs=0, bl=1 */
    data_t[1] = (uint8_t)(nibble_hi & 0xF0U) | 0x08U; /* en=0, rs=0, bl=1 */
    HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, data_t, 2U, LCD_I2C_TIMEOUT_MS);
}

static uint8_t lcd_detect_address(void) {
    static const uint8_t pcf_candidates[] = {
        0x27U, 0x3FU, 0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U
    };

    for (uint8_t i = 0U; i < (uint8_t)(sizeof(pcf_candidates) / sizeof(pcf_candidates[0])); i++) {
        uint16_t addr = (uint16_t)((uint16_t)pcf_candidates[i] << 1);
        if (HAL_I2C_IsDeviceReady(&hi2c1, addr, 2U, 20U) == HAL_OK) {
            s_lcd_addr  = addr;
            s_lcd_proto = LCD_PROTO_PCF8574;
            return 1U;
        }
    }

    if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_GROVE, 2U, 20U) == HAL_OK) {
        s_lcd_addr  = LCD_ADDR_GROVE;
        s_lcd_proto = LCD_PROTO_GROVE_3E;
        return 1U;
    }

    s_lcd_addr  = SLAVE_ADDRESS_LCD;
    s_lcd_proto = LCD_PROTO_PCF8574;
    return 0U;
}

void lcd_send_cmd(char cmd) {
    if (s_lcd_proto == LCD_PROTO_GROVE_3E) {
        uint8_t buf[2] = { 0x80U, (uint8_t)cmd };
        HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, buf, 2U, LCD_I2C_TIMEOUT_MS);
        return;
    }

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
    if (s_lcd_proto == LCD_PROTO_GROVE_3E) {
        uint8_t buf[2] = { 0x40U, (uint8_t)data };
        HAL_I2C_Master_Transmit(&hi2c1, s_lcd_addr, buf, 2U, LCD_I2C_TIMEOUT_MS);
        return;
    }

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
    /* Wait for LCD power-on (>40 ms) and detect I2C LCD controller */
    HAL_Delay(50);
    uint8_t found = lcd_detect_address();
    HAL_GPIO_WritePin(LED_PC9_GPIO_Port, LED_PC9_Pin, found ? GPIO_PIN_SET : GPIO_PIN_RESET);

    if (s_lcd_proto == LCD_PROTO_GROVE_3E) {
        lcd_send_cmd(0x38); /* 8-bit, 2 lines, 5x8 font */
        HAL_Delay(5);
        lcd_send_cmd(0x38);
        HAL_Delay(5);
        lcd_send_cmd(0x0C); /* display on, cursor off */
        HAL_Delay(5);
        lcd_send_cmd(0x01); /* clear display */
        HAL_Delay(5);
        lcd_send_cmd(0x06); /* entry mode: increment cursor */
        HAL_Delay(5);
        lcd_send_cmd(0x80);
        HAL_Delay(2);
        return;
    }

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
