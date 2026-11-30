/*
 * dht20.h
 *
 * Non-blocking 2-step I2C driver for DHT20 temperature & humidity sensor (Step 5).
 */

#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>

#define DHT20_I2C_ADDR  (0x38U << 1)

void dht20_init(void);
void dht20_read_task(void);

#endif /* INC_DHT20_H_ */
