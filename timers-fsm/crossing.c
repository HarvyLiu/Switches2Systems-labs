/*
 * crossing.c: the Part 4 crossing light on the board. The state table in
 * fsm.c decides what to show and what comes next; this loop shows it,
 * waits, reads the button and moves on. It never ends.
 */
#include "board.h"
#include "fsm.h"
#include "wait.h"

int main(void) {
  GPIO_DIR = LAMPS;            /* LEDs 0-4 are outputs; BTN0 stays an input */
  GPIO_PULLUP = BTN0;          /* BTN0 switches to ground: it needs the pull-up */
  uint32_t s = RED;
  for (;;) {
    GPIO_OUT = fsm[s].lamps;
    wait_us(fsm[s].time_ms * 1000u);
    uint32_t pressed = (GPIO_IN & BTN0) == 0;   /* BTN0 reads 0 when pressed */
    s = next_state(s, pressed);
  }
}
