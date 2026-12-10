/* i2c0.h: the ESP32-C3's I2C controller I2C0 (i2c0.c), writes only, on
 * GPIO4 (SDA) and GPIO5 (SCL) at 100 kHz, as in the i2c lab. */
#ifndef I2C0_H
#define I2C0_H

#include <stdint.h>

#define I2C0_OK      0   /* every byte we sent was ACKed */
#define I2C0_NACK    1   /* a byte we sent was not ACKed (no target at that address?) */
#define I2C0_TIMEOUT 2   /* the controller did not finish within 20 ms */

/* Clock and reset the controller, set 100 kHz timing, then route its two
 * signals to GPIO4 and GPIO5 as open-drain pins with the internal pull-ups. */
void i2c0_init(void);

/* START, address + write, first, buf[0..n-1], STOP. n is 0 to 30: with
 * the address and `first`, that fills the controller's 32-byte TX RAM. */
int i2c0_write(uint8_t addr7, uint8_t first, const uint8_t *buf, uint32_t n);

#endif
