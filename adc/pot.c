/* pot.c: read the potentiometer on GPIO0 four times a second and print the
 * code and the voltage in millivolts, using integers only. It never ends,
 * like every program on a chip.
 *
 * Each line averages 8 one-shot readings and shows the lowest and the
 * highest of them, so you can see how much the readings move.
 *
 * Wiring (diagram.json, the course's design): the potentiometer's VCC on
 * 3V3, GND on GND, and its wiper (SIG) on GPIO0, ADC1 channel 0. FULL_MV
 * says code 4095 stands for 3300 mV, the pot's top end: a course
 * convention for Wokwi, which turns the knob into a code in a straight line.
 */
#include "c3.h"
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"
#include "adcmath.h"
#include "adc.h"

#define FULL_MV   3300u
#define SAMPLES   8
#define PERIOD_US 250000u      /* a line every 250 ms */

int main(void) {
  watchdogs_off();
  systimer_init();
  adc_init();
  put_str("\n== adc: the knob on GPIO0 (ADC1 channel 0), code 4095 = 3300 mV ==\n");

  for (;;) {
    uint32_t t0 = now_us();
    uint16_t codes[SAMPLES];
    uint32_t lo = ADC_MAX_CODE, hi = 0;
    int ok = 1;
    for (int i = 0; i < SAMPLES; i++) {
      int c = adc_read(ADC_CHANNEL, ADC_ATTEN_12DB);
      if (c < 0) { ok = 0; break; }
      codes[i] = (uint16_t)c;
      if ((uint32_t)c < lo) lo = (uint32_t)c;
      if ((uint32_t)c > hi) hi = (uint32_t)c;
    }
    put_str("t=");
    put_dec(now_us() / 1000u);
    if (ok) {
      uint32_t code = adc_average(codes, SAMPLES);
      put_str(" ms  code ");
      put_dec(code);
      put_str(" (8 readings, ");
      put_dec(lo);
      put_str("..");
      put_dec(hi);
      put_str(") -> ");
      put_dec(adc_code_to_mv(code, FULL_MV));
      put_str(" mV\n");
    } else {
      put_str(" ms  no reading: ADC1_DONE did not come within 10 ms\n");
    }
    while (now_us() - t0 < PERIOD_US) { }   /* a line every 250 ms; right across a wrap */
  }
}
