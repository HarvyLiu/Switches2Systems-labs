/* adcmath.h: the arithmetic of a 12-bit ADC reading, in integers only
 * (adcmath.c). Pure logic: no register, so make test checks it on your own
 * computer.
 *
 * A 12-bit code runs from 0 to 4095. In this lab code 4095 stands for the
 * full-scale voltage, full_mv, and code 0 for 0 mV, in a straight line:
 *
 *     mV = code * full_mv / 4095        code = mV * 4095 / full_mv
 *
 * Every function rounds to the nearest whole number (a half goes up):
 * multiply first, add half the divisor, then divide.
 */
#ifndef ADCMATH_H
#define ADCMATH_H

#include <stdint.h>

#define ADC_MAX_CODE 4095u   /* 12 bits: 2^12 - 1 */

/* A code (0..4095) in millivolts, nearest. (2050, 3300) gives 1652. */
uint32_t adc_code_to_mv(uint32_t code, uint32_t full_mv);

/* The voltage across r2 in a divider: vin_mv on top of r1, r1 in series
 * with r2, r2 to ground. vin_mv * r2 / (r1 + r2), nearest, in millivolts.
 * (3300, 10000, 10000) gives 1650. Works while vin_mv * r2_ohm fits in 32
 * bits (3300 mV with r2 up to 1,000,000 ohms). */
uint32_t divider_mv(uint32_t vin_mv, uint32_t r1_ohm, uint32_t r2_ohm);

/* The code for a voltage, nearest; full_mv and above give 4095.
 * (1650, 3300) gives 2048. */
uint32_t adc_mv_to_code(uint32_t mv, uint32_t full_mv);

/* The value for APB_SARADC's ONETIME_SAMPLE register that picks ADC1,
 * `channel` (0..4) and `atten` (0..3), with START still 0 (c3.h's comment
 * on SARADC_ONETIME gives the fields). (0, 3) gives 0x81800000. */
uint32_t adc_onetime(uint32_t channel, uint32_t atten);

/* The average of n codes, nearest; n 0 gives 0. */
uint32_t adc_average(const uint16_t *codes, uint32_t n);

#endif
