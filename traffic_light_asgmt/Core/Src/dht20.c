/*
 * dht20.c
 *
 * Non-blocking 2-step I2C driver for DHT20 (address 0x38).
 * Step 1: Trigger measurement (0xAC, 0x33, 0x00).
 * Step 2 (>= 80 ms later, on next scheduler tick): Read 7 bytes, verify CRC-8,
 *         update g_temperature_x10, g_humidity_x10, g_dht20_valid.
 */

#include "dht20.h"
#include "global.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;

typedef enum {
    DHT20_STATE_TRIGGER = 0,
    DHT20_STATE_READ
} Dht20State_t;

static Dht20State_t s_dht_state = DHT20_STATE_TRIGGER;

static uint8_t dht20_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFFU;
    for (uint8_t i = 0U; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if (crc & 0x80U) {
                crc = (uint8_t)((crc << 1) ^ 0x31U);
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

static void dht20_reset_reg(uint8_t reg) {
    uint8_t tx[3] = { reg, 0x00U, 0x00U };
    uint8_t rx[3] = { 0U, 0U, 0U };

    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, tx, 3U, 50U) != HAL_OK) {
        return;
    }
    HAL_Delay(5);
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, rx, 3U, 50U) != HAL_OK) {
        return;
    }
    HAL_Delay(10);

    tx[0] = (uint8_t)(0xB0U | reg);
    tx[1] = rx[1];
    tx[2] = rx[2];
    HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, tx, 3U, 50U);
}

void dht20_init(void) {
    /* Startup calibration check runs once before scheduler loop */
    HAL_Delay(100);

    uint8_t cmd    = 0x71U;
    uint8_t status = 0U;
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, &cmd, 1U, 50U) == HAL_OK &&
        HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, &status, 1U, 50U) == HAL_OK) {
        if ((status & 0x18U) != 0x18U) {
            dht20_reset_reg(0x1BU);
            dht20_reset_reg(0x1CU);
            dht20_reset_reg(0x1EU);
        }
    }

    g_temperature_x10 = 0;
    g_humidity_x10    = 0;
    g_dht20_valid     = 0U;
    s_dht_state       = DHT20_STATE_TRIGGER;
}

void dht20_read_task(void) {
    if (s_dht_state == DHT20_STATE_TRIGGER) {
        uint8_t cmd[3] = { 0xACU, 0x33U, 0x00U };
        if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3U, 20U) == HAL_OK) {
            s_dht_state = DHT20_STATE_READ;
        } else {
            HAL_I2C_DeInit(&hi2c1);
            HAL_I2C_Init(&hi2c1);
            g_dht20_valid = 0U;
        }
        return;
    }

    uint8_t buf[7] = { 0 };
    s_dht_state = DHT20_STATE_TRIGGER;

    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, buf, 7U, 20U) != HAL_OK) {
        HAL_I2C_DeInit(&hi2c1);
        HAL_I2C_Init(&hi2c1);
        g_dht20_valid = 0U;
        return;
    }

    /* Bit 7 == 1 means sensor is still busy */
    if ((buf[0] & 0x80U) != 0U) {
        return;
    }

    if (dht20_crc8(buf, 6U) != buf[6]) {
        g_dht20_valid = 0U;
        return;
    }

    uint32_t raw_humi = ((uint32_t)buf[1] << 12) |
                        ((uint32_t)buf[2] << 4)  |
                        ((uint32_t)(buf[3] >> 4) & 0x0FU);

    uint32_t raw_temp = (((uint32_t)buf[3] & 0x0FU) << 16) |
                        ((uint32_t)buf[4] << 8)            |
                        (uint32_t)buf[5];

    g_humidity_x10    = (uint16_t)(((uint64_t)raw_humi * 1000ULL) >> 20);
    g_temperature_x10 = (int16_t)((int32_t)(((uint64_t)raw_temp * 2000ULL) >> 20) - 500);
    g_dht20_valid     = 1U;
    g_lcd_dirty       = 1U;
}
