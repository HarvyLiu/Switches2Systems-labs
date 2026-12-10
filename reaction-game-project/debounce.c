/*
 * debounce.c: the quiet-time rule for the button (debounce.h), with the
 * time each press began. Pure logic: make test-debounce checks it on your
 * own computer.
 */
#include "debounce.h"

void debounce_init(struct debounce *d, uint32_t now, uint32_t level) {
  d->last_edge = now - QUIET_MS;
  d->first_edge = d->last_edge;
  d->settled = level;
}

/*
 * TODO (checkpoint 2): an edge restarts the quiet time, as in
 * crossing-project (the line below). Before it, remember when this burst
 * of edges began: if the button had been quiet for at least QUIET_MS
 * before this edge (now - d->last_edge, right across the clock's wrap),
 * this edge is the first of a new burst, so store now in d->first_edge.
 */
void debounce_edge(struct debounce *d, uint32_t now) {
  d->last_edge = now;
}

/* After QUIET_MS with no edge, the level has settled: a new settled 0 is a
 * press, which began at the burst's first edge. */
uint32_t debounce_tick(struct debounce *d, uint32_t now, uint32_t level, uint32_t *began) {
  if (now - d->last_edge < QUIET_MS)
    return 0;                  /* still bouncing */
  if (level == d->settled)
    return 0;                  /* nothing new */
  d->settled = level;
  if (level != 0)
    return 0;                  /* a release */
  *began = d->first_edge;
  return 1;                    /* a press */
}
