/* pwm.h: one PWM output from the LEDC (pwm.c): low-speed timer 0 counts
 * from the 40 MHz XTAL clock, channel 0 compares and drives one pin. */
#ifndef PWM_H
#define PWM_H

#include <stdint.h>

#define LEDC_XTAL_HZ 40000000u   /* XTAL_CLK, picked with LEDC_CONF's APB_CLK_SEL = 3 */
#define PWM_PIN      3           /* the course's LED pin (diagram.json) */

/* Starts timer 0 at hz with a counter of `bits` bits, and channel 0 on
 * `pin` with duty 0. Returns the divider field it used (pwm_math.c), or
 * 0, without touching a register, if that frequency cannot be made. */
uint32_t pwm_init(uint32_t pin, uint32_t hz, uint32_t bits);

/* Sets channel 0's duty, in timer ticks (0 .. 2^bits); it starts at the
 * timer's next overflow, the start of the next period. */
void pwm_set(uint32_t ticks);

#endif
