/*
 * wait.c: a delay timed by the board timer instead of by counting loop
 * turns. It is in a file of its own so that make asm can show it.
 */
#include "board.h"
#include "timer.h"
#include "wait.h"

/* TODO (step 4): read MTIME_LO once into start, then keep reading it until
 * elapsed(now, start) reaches us. */
void wait_us(uint32_t us) {
  (void)us;
}
