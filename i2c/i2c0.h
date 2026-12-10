/* i2c0.h: the ESP32-C3's I2C controller I2C0 as the bus controller
 * (i2c0.c), on GPIO4 (SDA) and GPIO5 (SCL) at 100 kHz. */
#ifndef I2C0_H
#define I2C0_H

#include <stdint.h>

#define I2C0_OK      0   /* every byte we sent was ACKed */
#define I2C0_NACK    1   /* a byte we sent was not ACKed (no target at that address?) */
#define I2C0_TIMEOUT 2   /* the controller did not finish within 20 ms */

/* Clock and reset the controller, route its two signals to GPIO4 and GPIO5
 * as open-drain pins with the internal pull-ups, and set 100 kHz timing. */
void i2c0_init(void);

/* START, address + write, buf[0..n-1], STOP (n from 0 to 31; n = 0 sends
 * only the address, which is how a scan asks "is anyone there?"). */
int i2c0_write(uint8_t addr7, const uint8_t *buf, int n);

/* Read n registers (1 to 32) from target addr7, starting at register reg,
 * with i2c_build_read()'s command list. */
int i2c0_read_reg(uint8_t addr7, uint8_t reg, uint8_t *out, int n);

#endif
