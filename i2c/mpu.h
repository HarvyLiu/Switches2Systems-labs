/* mpu.h: a small driver for the MPU-6050 motion sensor (mpu.c), as an I2C
 * target at address 0x68 (its AD0 pin low). Register numbers and reset
 * values are from InvenSense's MPU-6000/MPU-6050 Register Map, Rev 4.0. */
#ifndef MPU_H
#define MPU_H

#include <stdint.h>

#define MPU_ADDR         0x68
#define MPU_ACCEL_XOUT_H 0x3B   /* six bytes: X high, X low, Y high, Y low, Z high, Z low */
#define MPU_PWR_MGMT_1   0x6B   /* bit 6 SLEEP; 0x40 at reset: the sensor starts asleep */
#define MPU_WHO_AM_I     0x75   /* reads 0x68 */

/* Wake the sensor: write 0x00 to PWR_MGMT_1. Returns I2C0_OK or an error. */
int mpu_init(void);

/* Read WHO_AM_I into *who. Returns I2C0_OK or an error. */
int mpu_who_am_i(uint8_t *who);

/* Read the six accelerometer bytes into raw[6] (for printing) and the three
 * readings, in mg at the reset range of +-2 g, into mg[3]. */
int mpu_accel_mg(uint8_t raw[6], int32_t mg[3]);

#endif
