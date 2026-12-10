/*
 * fsm.c: the crossing's state table, and the tick and the press that drive
 * it. Pure logic, with no registers: make test-fsm checks it on your own
 * computer.
 */
#include "fsm.h"

/*
 * The table. Red, red and amber, and amber ignore requests, so both next
 * states are the same. Green stays green for at least 200 ticks (2 s, the
 * minimum green); after that, it moves on to amber as soon as a request is
 * waiting.
 */
const struct state fsm[NUM_STATES] = {
  [RED]       = { CAR_RED | WALK_GREEN,           200, { RED_AMBER, RED_AMBER }, "cars red, people cross" },
  [RED_AMBER] = { CAR_RED | CAR_AMBER | WALK_RED, 100, { GREEN, GREEN },         "cars red and amber" },
  [GREEN]     = { CAR_GREEN | WALK_RED,           200, { GREEN, AMBER },         "cars green" },
  [AMBER]     = { CAR_AMBER | WALK_RED,           100, { RED, RED },             "cars amber" },
};

/* As in your timers-fsm lab: row s, column request. */
uint32_t next_state(uint32_t s, uint32_t request) {
  return fsm[s].next[request];
}

void crossing_start(volatile struct crossing *c) {
  c->state = RED;
  c->now = 0;
  c->entered = 0;
  c->request = 0;
  c->presses = 0;
  c->changed = 1;
}

/*
 * TODO (checkpoint 1): one tick.
 *   - Count the tick: c->now goes up by 1.
 *   - If the state has lasted fewer ticks than its row's ticks, nothing
 *     else happens: return 0. Measure that as c->now - c->entered, which
 *     stays right when the count wraps around (as elapsed() did).
 *   - Otherwise ask next_state() with c->request. If it is the same state,
 *     return 0 (green with nobody waiting stays green).
 *   - If it is a new state: store it, set c->entered to c->now and
 *     c->changed to 1. When the new state is RED, the people's walk begins,
 *     so their request is served: clear c->request. Return 1.
 */
uint32_t crossing_tick(volatile struct crossing *c) {
  c->now++;
  return 0;
}

/*
 * TODO (checkpoint 1): an accepted press, in any state. Count it in
 * c->presses, and latch the request: set c->request to 1. It stays 1 until
 * the walk begins (crossing_tick clears it), so a press in red, amber or
 * the minimum green is remembered.
 */
void crossing_press(volatile struct crossing *c) {
  (void)c;
}
