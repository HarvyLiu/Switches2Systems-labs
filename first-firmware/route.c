/* route.c: the register writes that send a signal to a pin, through the
 * GPIO matrix and the IO MUX (TRM v1.4 section 5.5). */
#include "c3.h"
#include "pins.h"
#include "route.h"

void pin_output(unsigned pin, unsigned signal) {
  /* TODO (checkpoint 3): three register writes.
   *  1. GPIO_FUNC_OUT_SEL(pin): the signal, from out_sel_value(). OEN_SEL is
   *     1 for a peripheral's signal (the pin is always an output) and 0 for
   *     OUT_SIMPLE.
   *  2. GPIO_ENABLE_W1TS: only the pin's bit, so the pin becomes an output.
   *  3. IO_MUX(pin): the GPIO function (1), drive strength 2, input enabled
   *     (so GPIO_IN can read the pin back), no pull-up, no pull-down, from
   *     iomux_value(). */
  (void)pin; (void)signal;
}

void route_pins(void) {
  GPIO_OUT_W1TC = 1u << LED_PIN;        /* the LED starts off */
  pin_output(LED_PIN, OUT_SIMPLE);      /* GPIO_OUT's bit 3 drives GPIO3 */
  /* TODO (checkpoint 4): send UART0's transmit signal to TX7_PIN as well. */
}
