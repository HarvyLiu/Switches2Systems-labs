/* pwm_math.c: the divider, the duty and the fade (see pwm_math.h).
 * Pure logic: make test checks it on your own computer. */
#include "pwm_math.h"

uint32_t ledc_div_field(uint32_t clk_hz, uint32_t pwm_hz, uint32_t bits) {
  /* TODO (checkpoint 1): return clk_hz * 256 / (pwm_hz * 2^bits), rounded
   * down, or 0 if bits is not 1..14, pwm_hz is 0, or the result is not
   * 256..0x3FFFF. 40000000 * 256 does not fit in 32 bits: do the
   * arithmetic in uint64_t. Multiply before you divide. */
  (void)clk_hz;
  (void)pwm_hz;
  (void)bits;
  return 0;
}

uint32_t ledc_duty_ticks(uint32_t per_mille, uint32_t bits) {
  /* TODO (checkpoint 2): per_mille * 2^bits / 1000, rounded down; over
   * 1000 counts as 1000; bits outside 1..14 give 0. */
  (void)per_mille;
  (void)bits;
  return 0;
}

uint32_t ledc_timer_conf(uint32_t field, uint32_t bits) {
  /* TODO (checkpoint 3): the field in bits 21:4, bits in bits 3:0. */
  (void)field;
  (void)bits;
  return 0;
}

uint32_t ledc_duty_reg(uint32_t ticks) {
  /* TODO (checkpoint 3): the ticks in bits 18:4. */
  (void)ticks;
  return 0;
}

uint32_t fade_step(uint32_t k, uint32_t step, uint32_t bits) {
  /* TODO (checkpoint 4): n = 2^bits / step steps up, then n steps down:
   * one fade is 2 * n steps long. Find where k is inside its fade first
   * (k % (2 * n)), then the duty. */
  (void)k;
  (void)step;
  (void)bits;
  return 0;
}
