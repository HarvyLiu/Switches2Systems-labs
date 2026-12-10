/*
 * tests/spin.c: main's wait loop from keys.c, with the wfi taken out.
 *
 * Nothing in this loop changes the ring, so unless head and tail are
 * volatile, gcc may load them once and never again: the loop would spin
 * forever, even after the handler has put a key in. make asm shows what
 * gcc makes of it at -O2, and make test-volatile checks that the loop
 * loads the ring again on every turn.
 */
#include "../ring.h"

void spin(const struct ring *r) {
  while (ring_empty(r)) {
    /* nothing: just look again */
  }
}
