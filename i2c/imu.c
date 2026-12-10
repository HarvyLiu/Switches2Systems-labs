/* imu.c: the lab's program. It reads the MPU-6050's WHO_AM_I by hand
 * (bit-banged, bb.c), then switches the pins to the I2C controller (i2c0.c)
 * and uses the driver (mpu.c): a scan of the bus, WHO_AM_I, PWR_MGMT_1, the
 * wake-up write, and then the accelerometer in mg every 500 ms, forever.
 *
 * Wiring (diagram.json, the course's design): SDA on GPIO4 and SCL on GPIO5,
 * to the MPU-6050 and to the logic analyzer's D0 (SDA) and D1 (SCL).
 */
#include "c3.h"
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"
#include "i2cbits.h"
#include "bb.h"
#include "bbpins.h"
#include "i2c0.h"
#include "mpu.h"

static void put_hex8(uint8_t v) {
  put_char("0123456789abcdef"[v >> 4]);
  put_char("0123456789abcdef"[v & 15u]);
}

static void put_sdec(int32_t v) {
  if (v < 0) {
    put_char('-');
    put_dec(0u - (uint32_t)v);
  } else {
    put_dec((uint32_t)v);
  }
}

static const char *status(int r) {
  return r == I2C0_OK ? "OK" : r == I2C0_NACK ? "NACK" : "TIMEOUT";
}

int main(void) {
  watchdogs_off();
  systimer_init();
  put_str("\n== i2c lab: the MPU-6050 by hand, then over I2C0 ==\n");

  /* 1. By hand: the same read the controller does below. */
  bb_pins_init();
  uint8_t who = 0;
  int ok = bb_read_reg(&bb_gpio, MPU_ADDR, MPU_WHO_AM_I, &who, 1);
  put_str("bit-banged: WHO_AM_I (0x75) = 0x");
  put_hex8(who);
  put_str(ok ? "\n" : " (no ACK)\n");
  bb_start(&bb_gpio);
  int ack = bb_write_byte(&bb_gpio, i2c_addr_byte(0x50, 0));
  bb_stop(&bb_gpio);
  put_str(ack ? "bit-banged: address 0x50: ACK\n" : "bit-banged: address 0x50: NACK\n");

  /* 2. The I2C controller: who answers? Addresses 0x08 to 0x77 (the
   * others are reserved by the I2C specification). */
  i2c0_init();
  put_str("scan:");
  for (uint8_t a = 0x08; a < 0x78; a++) {
    int r = i2c0_write(a, 0, 0);
    if (r == I2C0_TIMEOUT) { put_str(" TIMEOUT"); break; }
    if (r == I2C0_OK) { put_str(" 0x"); put_hex8(a); }
  }
  put_str("\n");

  int r = mpu_who_am_i(&who);
  put_str("WHO_AM_I (0x75) = 0x");
  put_hex8(who);
  put_str(" ");
  put_str(status(r));
  put_str("\n");

  uint8_t pwr = 0;
  r = i2c0_read_reg(MPU_ADDR, MPU_PWR_MGMT_1, &pwr, 1);
  put_str("PWR_MGMT_1 (0x6b) = 0x");
  put_hex8(pwr);
  put_str(" ");
  put_str(status(r));
  put_str("\n");

  put_str("wake: ");
  put_str(status(mpu_init()));
  put_str("\n");

  /* 3. The accelerometer, about every 500 ms (timed by the SYSTIMER). */
  for (;;) {
    delay_us(500000u);
    uint8_t raw[6] = { 0 };
    int32_t mg[3] = { 0 };
    r = mpu_accel_mg(raw, mg);
    put_str("accel bytes");
    for (int i = 0; i < 6; i++) { put_str(" "); put_hex8(raw[i]); }
    put_str(" ->");
    for (int i = 0; i < 3; i++) { put_str(" "); put_sdec(mg[i]); put_str(" mg"); }
    put_str(r == I2C0_OK ? "\n" : " (error)\n");
  }
}
