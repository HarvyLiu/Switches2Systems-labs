/*
 * debounce.c: the quiet-time rule for BTN0 (debounce.h). Pure logic: make
 * test-debounce checks it on your own computer.
 */
#include "debounce.h"

void debounce_init(struct debounce *d, uint32_t now, uint32_t level) {
  d->last_edge = now - QUIET_US;
  d->settled = level;
}

/*
 * TODO (checkpoint 2): an edge restarts the quiet time. Remember when it
 * came, in d->last_edge.
 */
void debounce_edge(struct debounce *d, uint32_t now) {
  (void)d;
  (void)now;
}

/*
 * TODO (checkpoint 2): one tick.
 *   - If BTN0 has been quiet for less than QUIET_US (now - d->last_edge,
 *     right across the timer's wrap, as elapsed() was), it is still
 *     bouncing: return 0.
 *   - Otherwise level has settled. If it is the same as d->settled,
 *     nothing happened: return 0.
 *   - If it is new, store it in d->settled. It is a press only if the new
 *     level is 0: return 1 then, and 0 for a release.
 */
uint32_t debounce_tick(struct debounce *d, uint32_t now, uint32_t level) {
  (void)d;
  (void)now;
  (void)level;
  return 0;
}
