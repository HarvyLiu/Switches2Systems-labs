/*
 * crossing.c: the pedestrian crossing on the board, driven by interrupts.
 *
 *   - The timer interrupt comes every 10 ms (a tick) and moves the state
 *     machine on (fsm.c).
 *   - BTN0's interrupt comes on every edge and restarts its quiet time;
 *     each tick, the quiet-time rule (debounce.c) turns a settled press
 *     into one press.
 *   - The UART's interrupt puts each byte from the terminal in a ring
 *     buffer; a 'p' is a press too.
 *   - main sleeps in wfi, and wakes to log each new state over the UART.
 */
#include "board.h"
#include "csr.h"
#include "fsm.h"
#include "debounce.h"
#include "log.h"
#include "ring.h"

void trap_entry(void);            /* trap.s */

static volatile struct crossing cross;   /* shared: the handlers and main */
static struct debounce btn;              /* only the handlers use it */
static struct ring rx;                   /* bytes from the terminal */

/* Light the lamps of the current state, and LED5 while a request waits. */
static void show(void) {
  GPIO_OUT = fsm[cross.state].lamps | (cross.request ? REQUEST_LAMP : 0);
}

/* ---- The UART: 115200 baud, 8N1, sending by polling THRE ---------------- */

static void uart_init(void) {
  UART_LCR = LCR_DLAB;     /* offsets 0 and 1 are the divisor */
  UART_DLL = 1;            /* divisor 1: 1,843,200 / (16 x 1) = 115200 baud */
  UART_DLM = 0;
  UART_LCR = LCR_8N1;      /* back to RBR/THR and IER; 8 data bits, no parity, 1 stop bit */
}

static void uart_puts(const char *s) {
  while (*s) {
    while ((UART_LSR & LSR_THRE) == 0) {}
    UART_THR = (uint8_t)*s++;
  }
}

/* ---- The timer: one tick every TICK_US ----------------------------------- */

/* Move mtimecmp on by us, as a 64-bit number. The low word is set to all
 * ones first, so no false interrupt can come between the two stores. */
static void timer_after(uint32_t us) {
  uint32_t lo = MTIMECMP_LO, hi = MTIMECMP_HI;
  uint32_t next = lo + us;
  if (next < lo)
    hi++;                  /* the low word wrapped: carry into the high word */
  MTIMECMP_LO = 0xFFFFFFFFu;
  MTIMECMP_HI = hi;
  MTIMECMP_LO = next;
}

/* ---- The handlers --------------------------------------------------------- */

/*
 * Each tick: has BTN0 settled into a press? Returns 1 if it has.
 * TODO (checkpoint 2): read BTN0's level now (0 or 1), and give it to
 * debounce_tick(&btn, ...) with the board time (MTIME_LO). If it says 1,
 * the press counts: crossing_press(&cross), and return 1 (on_tick then
 * calls show(), which lights LED5). Otherwise return 0.
 */
static uint32_t button_tick(void) {
  return 0;
}

static void on_tick(void) {
  timer_after(TICK_US);    /* the next tick, exactly 10 ms after this one */
  uint32_t lamps = button_tick();      /* a press lights LED5 */
  if (crossing_tick(&cross))
    lamps = 1;
  if (lamps)
    show();
}

/*
 * An edge of BTN0.
 * TODO (checkpoint 2): write this handler.
 *   - Acknowledge first: write BTN0's bit to GPIO_FLAG (write 1 to clear).
 *     Until you do, FLAG & IE keeps requesting the interrupt, and the
 *     handler runs again the moment it returns.
 *   - Then restart the quiet time: debounce_edge(&btn, ...) with the board
 *     time (MTIME_LO).
 */
static void on_button(void) {
}

/* The UART has received data: reading RBR takes the byte and clears DR. */
static void on_uart(void) {
  while (UART_LSR & LSR_DR)
    ring_put(&rx, UART_RBR);
}

/* Called by trap_entry for every trap, with the caller-saved registers saved. */
void trap_handler(void) {
  uint32_t cause = read_mcause();
  if (cause == (MCAUSE_INTERRUPT | CAUSE_TIMER)) {
    on_tick();
  } else if (cause == (MCAUSE_INTERRUPT | CAUSE_BOARD)) {
    /* A board device: ask each one. */
    if (GPIO_FLAG & GPIO_IE)
      on_button();
    if ((UART_IIR & IIR_NONE) == 0)
      on_uart();
  } else {
    EXIT = 100 + (cause & 0xFFu);   /* no other trap is expected: stop and say which */
  }
}

int main(void) {
  uart_init();
  GPIO_DIR = LAMPS;                 /* LEDs 0-5 are outputs; BTN0 stays an input */
  GPIO_PULLUP = BTN0;               /* BTN0 switches to ground: it needs the pull-up */
  GPIO_FALL = BTN0;                 /* both edges set FLAG: the quiet time needs every edge */
  GPIO_RISE = BTN0;
  GPIO_FLAG = BTN0;                 /* no old flag */
  GPIO_IE = BTN0;                   /* BTN0's flag requests the interrupt */
  UART_IER = IER_RDA;               /* received data requests the interrupt */

  crossing_start(&cross);
  debounce_init(&btn, MTIME_LO, (GPIO_IN & BTN0) ? 1u : 0u);
  show();
  uart_puts("crossing\r\n");

  write_mtvec(trap_entry);
  MTIMECMP_LO = 0xFFFFFFFFu;        /* the first tick, 10 ms from now */
  MTIMECMP_HI = MTIME_HI;
  MTIMECMP_LO = MTIME_LO + TICK_US;
  set_mie(MIE_MTIE | MIE_MEIE);
  irq_on();

  /*
   * TODO (checkpoint 3): the main loop. Each turn:
   *   - With interrupts off (irq_off), take what main needs from the shared
   *     data: cross.changed (then set it back to 0), the state, its start
   *     in ms (cross.entered * TICK_MS) and cross.presses; and one byte from
   *     the ring with ring_get(&rx) (-1 if it is empty).
   *   - If nothing changed and no byte came, sleep: wfi(), still with
   *     interrupts off. Then irq_on().
   *   - If the state changed, log it: log_line() into a char array of
   *     LOG_MAX bytes, then uart_puts() it.
   *   - If the byte was 'p', it is a press from the terminal: with
   *     interrupts off, crossing_press(&cross) and show().
   */
  for (;;) {
  }
}
