/*
 * debounce.c: the quiet time rule, with edges and ticks (debounce.h).
 *
 * TODO 3: as given, debounce_tick() believes every reading at once, and
 * debounce_edge() throws the edge away, so a tick that lands in a bounce
 * can count a press too early, or count a short glitch. Write the rule:
 *   - debounce_edge: remember now as the time of the last edge.
 *   - debounce_tick: if fewer than QUIET_US us have passed since the last
 *     edge (now - last_edge, unsigned), return 0 and change nothing.
 *     Otherwise accept the reading: return 1 if it is pressed and the
 *     state was released, and make it the new state.
 * Then make test.
 */
#include "debounce.h"

void debounce_init(struct debounce *d) {
  d->last_edge = 0;
  d->pressed = 0;
}

void debounce_edge(struct debounce *d, uint32_t now) {
  (void)d;
  (void)now;
}

uint32_t debounce_tick(struct debounce *d, uint32_t now, uint32_t pressed) {
  (void)now;
  uint32_t press = pressed && !d->pressed;
  d->pressed = pressed;
  return press;
}
