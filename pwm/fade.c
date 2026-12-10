/* fade.c: main. A 1 kHz PWM signal with a 10-bit counter on the LED pin
 * (GPIO3), and a fade: the duty goes up from 0 to 1024 ticks in steps of
 * 128, then back down, one step every 100 ms, forever, with a line per
 * step. The step plan is the course's own design. */
#include "c3.h"
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"
#include "pwm.h"
#include "pwm_math.h"

#define PWM_HZ    1000u
#define PWM_BITS  10u
#define FADE_STEP 128u
#define STEP_US   100000u

int main(void) {
  watchdogs_off();
  systimer_init();
  put_str("\nfade: LEDC at 1 kHz, 10 bits, on GPIO3\n");

  uint32_t field = pwm_init(PWM_PIN, PWM_HZ, PWM_BITS);
  if (field == 0) {
    put_str("pwm_init: that frequency cannot be made (checkpoint 1?)\n");
    for (;;) { }
  }
  put_str("divider field ");
  put_dec(field);
  put_str(" (A ");
  put_dec(field >> 8);
  put_str(", B ");
  put_dec(field & 0xFFu);
  put_str("), LEDC_TIMER0_CONF = ");
  put_hex(LEDC_TIMER0_CONF);
  put_str("\n");

  uint32_t start = now_us();
  for (uint32_t k = 0;; k++) {
    uint32_t ticks = fade_step(k, FADE_STEP, PWM_BITS);
    pwm_set(ticks);
    put_str("duty ");
    put_dec(ticks);
    put_str(" of 1024\n");
    while (now_us() - start < STEP_US) { }   /* timers-fsm's next deadline */
    start += STEP_US;
  }
}
