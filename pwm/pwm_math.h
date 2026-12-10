/* pwm_math.h: the numbers behind an LEDC PWM signal, pure logic
 * (pwm_math.c): no registers, so make test checks it on your own computer.
 *
 * One LEDC timer counts from 0 to 2^bits - 1 and starts again: one PWM
 * period. It counts once every LEDC_CLK_DIV clock cycles, where
 * LEDC_CLK_DIV = A + B/256 is a fixed-point number with 8 fraction bits,
 * kept as the one 18-bit number A * 256 + B (the "divider field"). So
 *
 *   f_PWM = f_clk / (LEDC_CLK_DIV * 2^bits)
 *
 * (ESP32-C3 Technical Reference Manual v1.4, section 32.3.2).
 */
#ifndef PWM_MATH_H
#define PWM_MATH_H

#include <stdint.h>

/* Checkpoint 1. The divider field A * 256 + B that makes a PWM signal of
 * pwm_hz from a clock of clk_hz with a counter of `bits` bits:
 *   clk_hz * 256 / (pwm_hz * 2^bits), rounded down (C's integer division).
 * ledc_div_field(40000000, 1000, 10) is 10000 (A 39, B 16).
 * It returns 0 when that cannot be done: bits outside 1..14 (the counter
 * has 14 bits), pwm_hz 0, or a field outside 256..0x3FFFF (A must be 1 to
 * 1023: A has 10 bits, and a divider below 1 cannot slow a clock down). */
uint32_t ledc_div_field(uint32_t clk_hz, uint32_t pwm_hz, uint32_t bits);

/* Checkpoint 2. The duty in counter ticks for a duty cycle in per mille
 * (thousandths: 250 is 25 %): per_mille * 2^bits / 1000, rounded down.
 * ledc_duty_ticks(250, 10) is 256. Over 1000 counts as 1000 (always on,
 * 2^bits ticks). Bits outside 1..14 give 0. */
uint32_t ledc_duty_ticks(uint32_t per_mille, uint32_t bits);

/* Checkpoint 3. The register values (c3.h).
 * LEDC_TIMER0_CONF: the divider field in bits 21:4, the resolution (bits)
 * in bits 3:0. ledc_timer_conf(10000, 10) is 0x0002710a. */
uint32_t ledc_timer_conf(uint32_t field, uint32_t bits);

/* LEDC_CH0_DUTY: the duty in ticks in bits 18:4 (bits 3:0 are a fraction
 * of a tick, which this lab leaves 0). ledc_duty_reg(256) is 0x1000. */
uint32_t ledc_duty_reg(uint32_t ticks);

/* Checkpoint 4. Step k of a fade that goes up from 0 to 2^bits in steps
 * of `step` ticks, then back down, and starts again:
 *   step 256, bits 10: 0, 256, 512, 768, 1024, 768, 512, 256, 0, 256, ...
 * `step` divides 2^bits; step 0 gives 0. Any k works, up to 0xFFFFFFFF. */
uint32_t fade_step(uint32_t k, uint32_t step, uint32_t bits);

#endif
