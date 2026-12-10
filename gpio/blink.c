/*
 * blink.c: LED0 blinks. LED0 is on pin 0: it is lit while pin 0 is an
 * output and drives 1.
 *
 * Each turn of the loop reads GPIO_OUT, flips pin 0's bit and writes it
 * back, then waits. A board program never ends: main never returns.
 */
#include "board.h"
#include "delay.h"
#include "pins.h"

/* TODO checkpoint 3: the count that makes LED0 change every 500 ms
 * (make dump shows the instructions the board runs). */
#define COUNT 1u

int main(void) {
  /* TODO checkpoint 3: make pin 0 an output, and leave every other pin
   * as it is. */
  for (;;) {
    GPIO_OUT = with_pin_toggled(GPIO_OUT, 0);
    delay(COUNT);
  }
}
