/* mpu.c: the MPU-6050 driver (mpu.h), on top of i2c0.c. */
#include "i2c0.h"
#include "i2cbits.h"
#include "mpu.h"

int mpu_init(void) {
  uint8_t wake[2] = { MPU_PWR_MGMT_1, 0x00 };   /* register, then the value: SLEEP off */
  return i2c0_write(MPU_ADDR, wake, 2);
}

int mpu_who_am_i(uint8_t *who) {
  return i2c0_read_reg(MPU_ADDR, MPU_WHO_AM_I, who, 1);
}

int mpu_accel_mg(uint8_t raw[6], int32_t mg[3]) {
  int r = i2c0_read_reg(MPU_ADDR, MPU_ACCEL_XOUT_H, raw, 6);
  for (int i = 0; i < 3; i++) mg[i] = accel_mg(be16(raw[2 * i], raw[2 * i + 1]), 0);
  return r;
}
