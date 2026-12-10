/*
 * delay.c: a busy-wait delay. It is in a file of its own so that it is
 * never inlined into its caller, and so make asm and make test can find it.
 *
 * TODO checkpoint 2: make test-volatile says whether gcc -O2 kept this
 * loop. Change the loop so that it does.
 */
#include "delay.h"

void delay(uint32_t n) {
  for (uint32_t i = 0; i < n; i++) {
    /* nothing: just count */
  }
}
