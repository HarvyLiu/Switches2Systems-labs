/*
 * delay.c: a busy-wait delay. The counter is volatile, so the compiler must
 * load and store it on every turn: without volatile, gcc -O2 sees a loop
 * that changes nothing outside itself and removes it (make asm,
 * make test-volatile). It is in a file of its own so that it is never
 * inlined into its caller, and so the test can find it.
 */
#include "delay.h"

void delay(uint32_t n) {
  for (volatile uint32_t i = 0; i < n; i++) {
    /* nothing: just count */
  }
}
