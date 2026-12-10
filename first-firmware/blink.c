/* blink.c: your first firmware for the ESP32-C3. It says hello on UART0,
 * prints the routing registers route_pins() wrote, then switches the LED on
 * GPIO3 every 500 ms, timed by the SYSTIMER, with a line each time. It
 * never ends, like every program on a chip.
 *
 * Wiring (diagram.json): GPIO3 -> LED -> 220 ohm -> GND, so a 1 on the pin
 * lights the LED. The logic analyzer's D0 ("LED") watches GPIO3 and D1
 * ("TX7") watches GPIO7.
 */
#include "c3.h"
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"
#include "route.h"

#define HALF_US 500000u   /* on for 500 ms, off for 500 ms */

/* Microseconds from start to now, right across the wrap (timers-fsm). */
static uint32_t elapsed(uint32_t now, uint32_t start) {
  return now - start;
}

static void show(const char *name, uint32_t value) {
  put_str(name);
  put_str(" = ");
  put_hex(value);
  put_str("\n");
}

int main(void) {
  watchdogs_off();
  systimer_init();
  route_pins();
  put_str("\nhello from labs/first-firmware\n");
  show("IO_MUX(3)", IO_MUX(LED_PIN));
  show("GPIO_FUNC_OUT_SEL(3)", GPIO_FUNC_OUT_SEL(LED_PIN));
  show("IO_MUX(7)", IO_MUX(TX7_PIN));
  show("GPIO_FUNC_OUT_SEL(7)", GPIO_FUNC_OUT_SEL(TX7_PIN));

  uint32_t first = now_us();
  uint32_t start = first;   /* when this half period began */
  int on = 0;
  for (;;) {
    if (elapsed(now_us(), start) < HALF_US) continue;
    start += HALF_US;       /* the next half period starts at the deadline, not now: no drift */
    on = !on;
    if (on) GPIO_OUT_W1TS = 1u << LED_PIN;
    else GPIO_OUT_W1TC = 1u << LED_PIN;
    put_str(on ? "LED on at " : "LED off at ");
    put_dec(elapsed(now_us(), first));
    put_str(" us\n");
  }
}
