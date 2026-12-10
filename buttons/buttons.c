/*
 * buttons.c: counts presses of BTN0 and shows the count in binary on
 * LEDs 0-7.
 *
 * BTN0 (pin 8) switches to ground: it needs the pull-up, and it reads 0
 * while it is pressed (negative logic). The loop reads the pin once a turn,
 * gives the reading to the debounce filter (debounce.c), and waits with the
 * busy-wait delay, so one turn takes about 1 ms on the board.
 */
#include "board.h"
#include "debounce.h"
#include "delay.h"

/* The delay count that makes one turn of the loop below about 1 ms at -O2:
 * delay(SAMPLE_COUNT) runs the delay loop (make asm shows it) 195 times,
 * and the rest of the turn adds a few instructions more. */
#define SAMPLE_COUNT 195u

int main(void) {
  GPIO_DIR = LED_MASK;          /* LEDs 0-7 are outputs; BTN0 is an input */
  GPIO_PULLUP = BTN0;           /* BTN0 reads 1 while it is not pressed */

  struct debounce d;
  debounce_init(&d);
  uint32_t count = 0;
  for (;;) {
    uint32_t pressed = (GPIO_IN & BTN0) == 0;   /* negative logic: 0 = pressed */
    if (debounce_step(&d, pressed)) {
      count++;
      GPIO_OUT = count & LED_MASK;
    }
    delay(SAMPLE_COUNT);
  }
}
