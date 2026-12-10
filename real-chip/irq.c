/* irq.c: the course's interrupt demo for the ESP32-C3 (chapter real-chip).
 *
 * It prints what the CPU says about itself (misa, mtvec), calls a function
 * that starts at an address 2 more than a multiple of 4 (odd.s), and then
 * runs two interrupts through the chip's own interrupt controller:
 *
 *   SYSTIMER alarm 0, every 10 ms -> CPU interrupt ID 2, priority 1
 *   SYSTIMER alarm 1, every 50 ms -> CPU interrupt ID 5, priority 3
 *
 * For 200 ms at a time it counts how often each handler ran, with the
 * priority threshold at 1, 2, 3, 4 and back at 1. The IDs, priorities and
 * periods are the course's choices; any free IDs 1-31 would do.
 *
 * The board only needs its serial port (diagram.json). Nothing here reads
 * a pin.
 */
#include "c3.h"
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"

#define ID_FAST 2            /* CPU interrupt ID for alarm 0 */
#define ID_SLOW 5            /* CPU interrupt ID for alarm 1 */
#define PRI_FAST 1
#define PRI_SLOW 3
#define FAST_PERIOD (10u * 16000u)   /* 10 ms in SYSTIMER counts (16 per microsecond) */
#define SLOW_PERIOD (50u * 16000u)   /* 50 ms */

extern int odd_fn(void);     /* odd.s */

static volatile uint32_t ran_fast, ran_slow;   /* how often each handler ran */
static volatile uint32_t first_causes[6];       /* the first six mcause values */
static volatile uint32_t n_causes;

static uint32_t read_misa(void) { uint32_t v; __asm__ volatile ("csrr %0, misa" : "=r"(v)); return v; }
static uint32_t read_mtvec(void) { uint32_t v; __asm__ volatile ("csrr %0, mtvec" : "=r"(v)); return v; }

/* Entry 0 of the vector table: every exception comes here. */
__attribute__((interrupt("machine"))) void trap_exception(void) {
  uint32_t cause, epc;
  __asm__ volatile ("csrr %0, mcause" : "=r"(cause));
  __asm__ volatile ("csrr %0, mepc" : "=r"(epc));
  put_str("exception: mcause = "); put_hex(cause); put_str(", mepc = "); put_hex(epc); put_str("\n");
  for (;;) { }
}

/* Entries 1-31: every CPU interrupt comes here. mcause bit 31 says
 * "interrupt", and its low 5 bits are the CPU interrupt ID. */
__attribute__((interrupt("machine"))) void trap_interrupt(void) {
  uint32_t cause;
  __asm__ volatile ("csrr %0, mcause" : "=r"(cause));
  if (n_causes < 6) first_causes[n_causes++] = cause;
  uint32_t id = cause & 0x1Fu;
  if (id == ID_FAST) { SYSTIMER_INT_CLR = 1u << 0; ran_fast++; }   /* acknowledge alarm 0 */
  else if (id == ID_SLOW) { SYSTIMER_INT_CLR = 1u << 1; ran_slow++; }  /* acknowledge alarm 1 */
}

/* The TRM asks for interrupts off while these registers change, then a fence. */
static void set_threshold(uint32_t t) {
  __asm__ volatile ("csrci mstatus, 8");   /* MIE = 0 */
  CPU_INT_THRESH = t;
  __asm__ volatile ("fence");
  __asm__ volatile ("csrsi mstatus, 8");   /* MIE = 1 */
}

static void window(uint32_t threshold) {
  set_threshold(threshold);
  uint32_t fast0 = ran_fast, slow0 = ran_slow;
  delay_us(200000);
  put_str("  threshold "); put_dec(threshold);
  put_str(", 200 ms: ID 2 ran "); put_dec(ran_fast - fast0);
  put_str(" times, ID 5 ran "); put_dec(ran_slow - slow0); put_str(" times\n");
}

int main(void) {
  watchdogs_off();
  systimer_init();
  put_str("\n== real-chip: a vendor interrupt controller ==\n");
  put_str("misa  = "); put_hex(read_misa()); put_str("\n");
  put_str("mtvec = "); put_hex(read_mtvec()); put_str("\n");

  /* A call through a pointer, so the compiler cannot skip it. */
  int (*volatile fn)(void) = odd_fn;
  uint32_t at = (uint32_t)(uintptr_t)fn;
  put_str("odd_fn at "); put_hex(at); put_str(" (address mod 4 = "); put_dec(at & 3u); put_str(")\n");
  int r = fn();
  put_str("odd_fn returned "); put_dec((uint32_t)r); put_str(": no trap\n");

  /* The interrupt controller, with interrupts off while we set it up. */
  __asm__ volatile ("csrci mstatus, 8");
  INTMAP_SYSTIMER_T0 = ID_FAST;                 /* source -> CPU interrupt ID */
  INTMAP_SYSTIMER_T1 = ID_SLOW;
  CPU_INT_TYPE &= ~((1u << ID_FAST) | (1u << ID_SLOW));   /* 0 = level */
  CPU_INT_PRI(ID_FAST) = PRI_FAST;
  CPU_INT_PRI(ID_SLOW) = PRI_SLOW;
  CPU_INT_THRESH = 1;
  CPU_INT_ENABLE |= (1u << ID_FAST) | (1u << ID_SLOW);
  __asm__ volatile ("fence");
  put_str("ID 2: alarm 0 every 10 ms, priority 1\n");
  put_str("ID 5: alarm 1 every 50 ms, priority 3\n");

  /* The two SYSTIMER alarms, each repeating (period mode). */
  SYSTIMER_CONF |= SYSTIMER_CLK_EN | SYSTIMER_UNIT0_WORK_EN;
  SYSTIMER_CONF &= ~(SYSTIMER_TARGET0_WORK_EN | SYSTIMER_TARGET1_WORK_EN);
  SYSTIMER_TARGET0_CONF = (1u << 30) | FAST_PERIOD;   /* 30 PERIOD_MODE */
  SYSTIMER_TARGET1_CONF = (1u << 30) | SLOW_PERIOD;
  SYSTIMER_COMP0_LOAD = 1;
  SYSTIMER_COMP1_LOAD = 1;
  SYSTIMER_CONF |= SYSTIMER_TARGET0_WORK_EN | SYSTIMER_TARGET1_WORK_EN;
  SYSTIMER_INT_CLR = 3u;
  SYSTIMER_INT_ENA |= 3u;                        /* alarms 0 and 1 may interrupt */
  __asm__ volatile ("csrsi mstatus, 8");         /* MIE = 1: go */

  delay_us(120000);
  put_str("first mcause values:");
  for (uint32_t i = 0; i < n_causes; i++) { put_str(" "); put_hex(first_causes[i]); }
  put_str("\n");

  window(1);
  window(2);
  window(3);
  window(4);
  window(1);
  put_str("done\n");
  for (;;) { }
}
