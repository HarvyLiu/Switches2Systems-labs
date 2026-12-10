/* adcmath.c: a 12-bit reading in millivolts and back, a voltage divider,
 * the one-shot register value, and an average (adcmath.h says what each
 * function returns). Pure logic: no register, so make test checks it on
 * your own computer. */
#include "adcmath.h"

uint32_t adc_code_to_mv(uint32_t code, uint32_t full_mv) {
  /* TODO (checkpoint 1): code * full_mv / 4095, to the nearest mV. */
  (void)code;
  (void)full_mv;
  return 0;
}

uint32_t divider_mv(uint32_t vin_mv, uint32_t r1_ohm, uint32_t r2_ohm) {
  /* TODO (checkpoint 2): vin_mv * r2 / (r1 + r2), to the nearest mV. */
  (void)vin_mv;
  (void)r1_ohm;
  (void)r2_ohm;
  return 0;
}

uint32_t adc_mv_to_code(uint32_t mv, uint32_t full_mv) {
  /* TODO (checkpoint 3): mv * 4095 / full_mv, to the nearest code;
   * full_mv and above give 4095. */
  (void)mv;
  (void)full_mv;
  return 0;
}

uint32_t adc_onetime(uint32_t channel, uint32_t atten) {
  /* TODO (checkpoint 4): bit 31 picks ADC1, the channel goes in bits
   * 28:25 and the attenuation in bits 24:23; START (bit 29) stays 0. */
  (void)channel;
  (void)atten;
  return 0;
}

uint32_t adc_average(const uint16_t *codes, uint32_t n) {
  /* TODO (checkpoint 5): add them up, then divide by n, to the nearest
   * code. n 0 gives 0. */
  (void)codes;
  (void)n;
  return 0;
}
