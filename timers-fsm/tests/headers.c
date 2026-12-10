/*
 * tests/headers.c: board.h and the lab's own headers together in one file.
 * make test compiles it for the board with -Werror, so a typing mistake in
 * a header, or a name two of them both define, fails the build. It is
 * never run.
 */
#include "../board.h"
#include "../fsm.h"
#include "../timer.h"
#include "../wait.h"

uint32_t every_name(void) {
  uint32_t sum = MTIME_LO + GPIO_IN + GPIO_OUT + GPIO_DIR + GPIO_PULLUP + GPIO_PULLDOWN;
  GPIO_SET = LED(0) | LED_MASK | BTN0 | BTN1;
  GPIO_CLR = CAR_RED | CAR_AMBER | CAR_GREEN | WALK_RED | WALK_GREEN | LAMPS;
  sum += fsm[RED].lamps + fsm[RED_AMBER].time_ms + fsm[GREEN].next[0] + fsm[AMBER].next[1] + NUM_STATES;
  sum += next_state(GREEN, 1) + elapsed(sum, 0);
  wait_us(sum);
  return sum;
}
