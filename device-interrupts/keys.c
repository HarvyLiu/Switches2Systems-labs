/*
 * keys.c: echo keys with the key interrupt, no polling.
 *
 * The handler takes each key from the keyboard and puts it in the ring.
 * main sleeps with wfi until the ring has a key, prints it, and stops at
 * Enter. Its result, the exit code, is the number of keys the handler had
 * to drop because the ring was full.
 */
#include <stdint.h>
#include "csr.h"
#include "ring.h"

#define CONSOLE_OUT (*(volatile char *)0xFFFF0000u)
#define KEY_DATA    (*(volatile uint32_t *)0xFFFF0008u)
#define EXIT        (*(volatile uint32_t *)0xFFFF000Cu)

void trap_entry(void);         /* trap.s */

struct ring keys;              /* the handler fills it, main empties it */
volatile uint32_t dropped;     /* only the handler writes it */

/* Called by trap_entry for every trap, with the caller-saved registers saved. */
void trap_handler(void) {
  uint32_t cause = read_mcause();
  uint32_t code = cause & ~MCAUSE_INTERRUPT;

  if ((cause & MCAUSE_INTERRUPT) && code == CAUSE_KEY) {
    uint8_t c = (uint8_t)KEY_DATA;   /* reading the key clears mip.MEIP */
    if (!ring_put(&keys, c))
      dropped++;
  } else {
    /* No other trap is expected: stop with an exit code that names it. */
    EXIT = 100 + code;
  }
}

int main(void) {
  write_mtvec(trap_entry);
  set_mie(MIE_MEIE);           /* the keyboard may interrupt */
  set_mstatus(MSTATUS_MIE);    /* interrupts on */

  for (;;) {
    while (ring_empty(&keys))
      wfi();                   /* sleep; after any wake-up, check again */
    int c = ring_get(&keys);
    CONSOLE_OUT = (char)c;
    if (c == '\n')
      break;
  }
  return (int)dropped;
}
