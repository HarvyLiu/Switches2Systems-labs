/*
 * debounce.c: the debounce filter (debounce.h says what it must do).
 */
#include "debounce.h"

void debounce_init(struct debounce *d) {
  d->stable = 0;
  d->count = 0;
}

/*
 * TODO: this version accepts every change at once, so each bounce of the
 * switch counts as a press of its own (make test shows it). Write the quiet
 * time rule instead:
 *   - a sample that reads the accepted state (d->stable) sets d->count to 0;
 *   - a sample that reads the other state adds 1 to d->count, and when
 *     d->count reaches DEBOUNCE_SAMPLES, that state becomes d->stable and
 *     d->count goes back to 0;
 *   - return 1 only on the sample where d->stable changes from 0 to 1.
 */
uint32_t debounce_step(struct debounce *d, uint32_t pressed) {
  uint32_t press = pressed && !d->stable;
  d->stable = pressed;
  return press;
}
