/*
 * fsm.c: the crossing light's state table and next_state(). Pure logic,
 * with no registers: make test checks it on your own computer.
 */
#include "fsm.h"

/*
 * The table. The green row is done: cars green, people wait, and every
 * 10 ms the light looks at the button. Up, it stays green; pressed, it
 * moves on to amber.
 *
 * TODO (step 2): fill in the other three rows. Each one ignores the button,
 * so both next states are the same.
 *   red:           cars red, people cross,     2000 ms, then red and amber
 *   red and amber: cars red and amber, people wait, 1000 ms, then green
 *   amber:         cars amber, people wait,    1000 ms, then red
 */
const struct state fsm[NUM_STATES] = {
  [RED]       = { 0, 0, { RED, RED } },
  [RED_AMBER] = { 0, 0, { RED, RED } },
  [GREEN]     = { CAR_GREEN | WALK_RED, 10, { GREEN, AMBER } },
  [AMBER]     = { 0, 0, { RED, RED } },
};

/* TODO (step 3): look the next state up in the table: row s, column pressed. */
uint32_t next_state(uint32_t s, uint32_t pressed) {
  (void)pressed;
  return s;
}
