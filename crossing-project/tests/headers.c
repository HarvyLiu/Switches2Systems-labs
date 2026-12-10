/*
 * tests/headers.c: board.h, csr.h and the lab's own headers together in
 * one file. make test compiles it for the board with -Werror, so a typing
 * mistake in a header, or a name two of them both define, fails the build.
 * It is never run.
 */
#include "../board.h"
#include "../csr.h"
#include "../fsm.h"
#include "../debounce.h"
#include "../log.h"
#include "../ring.h"

uint32_t every_name(void) {
  static volatile struct crossing c;
  static struct debounce d;
  static struct ring r;
  char line[LOG_MAX];
  uint32_t sum = MTIME_LO + GPIO_IN + GPIO_FLAG + MTIMECMP_LO + MTIMECMP_HI + UART_LSR + UART_IIR;
  GPIO_SET = CAR_RED | CAR_AMBER | CAR_GREEN | WALK_RED | WALK_GREEN | REQUEST_LAMP | LAMPS | BTN0;
  sum += fsm[RED].lamps + fsm[RED_AMBER].ticks + fsm[GREEN].next[0] + fsm[AMBER].next[1] + NUM_STATES;
  sum += next_state(GREEN, 1) + TICK_US + TICK_MS + QUIET_US;
  crossing_start(&c);
  sum += crossing_tick(&c);
  crossing_press(&c);
  debounce_init(&d, sum, 1);
  debounce_edge(&d, sum);
  sum += debounce_tick(&d, sum, 0);
  sum += log_line(line, sum, fsm[c.state].name, c.presses);
  sum += (uint32_t)ring_put(&r, (uint8_t)line[0]) + (uint32_t)ring_get(&r) + (uint32_t)ring_empty(&r);
  irq_off();
  wfi();
  irq_on();
  set_mie(MIE_MTIE | MIE_MEIE);
  return sum + read_mcause() + MCAUSE_INTERRUPT + CAUSE_TIMER + CAUSE_KEY + CAUSE_BOARD + MSTATUS_MIE;
}
