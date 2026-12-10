/*
 * io.c: an interrupt-driven echo and press counter on the board.
 *
 * Three interrupts feed it:
 *   - the UART: each byte the terminal sends is put in the ring (ring.c);
 *     main takes the bytes out and sends them back (an echo);
 *   - the GPIO pins: every edge on BTN0, the press and each bounce;
 *   - the timer: a tick every TICK_US us, which debounces BTN0
 *     (debounce.c) and counts the presses. LEDs 0-7 show the count.
 * Between interrupts, main sleeps in wfi.
 *
 * The UART and the GPIO pins share one interrupt, the machine external
 * interrupt (mcause 11 on the board). So trap_handler tells the causes
 * apart in two steps: first mcause, then each device's own flags.
 *
 * TODO 1: board_irq, the UART. While IIR says received data is available
 *         (IIR_RDA), read RBR and put the byte in the ring. Reading RBR is
 *         what clears the UART's request. (Check: rxInOrder.)
 * TODO 2: board_irq, the GPIO pins. Read GPIO_FLAG & GPIO_IE. If BTN0's
 *         bit is set, write that bit back to GPIO_FLAG (write 1 to clear:
 *         the acknowledge), then call debounce_edge(&btn, MTIME_LO).
 *         (Checks: presses, longPress, acknowledge.)
 * TODO 3 is in debounce.c (make test).
 * TODO 4: main's loop. An interrupt that comes after the check and before
 *         the wfi is handled at once, but main then sleeps anyway. Switch
 *         interrupts off around the check and the wfi: irq_off(); check;
 *         wfi(); irq_on(). (make test-gap, make asm.)
 */
#include <stdint.h>
#include "board.h"
#include "csr.h"
#include "debounce.h"
#include "ring.h"
#include "uart.h"

#define TICK_US 10000u           /* a timer tick every 10 ms */

void trap_entry(void);           /* trap.s */

struct ring rx;                  /* the UART handler fills it, main empties it */
volatile uint32_t dropped;       /* bytes the ring had no room for */
struct debounce btn;             /* only the handlers use it */
volatile uint32_t presses;       /* only the tick writes it */

/* The timer interrupt: the next tick, then BTN0's reading for the debounce. */
static void tick(void) {
  MTIMECMP_LO = MTIMECMP_LO + TICK_US;   /* clears the request until then */
  uint32_t pressed = (GPIO_IN & BTN0) == 0;   /* BTN0 reads 0 when pressed */
  if (debounce_tick(&btn, MTIME_LO, pressed))
    presses++;
}

/* The machine external interrupt: the UART, the GPIO pins, or both. */
static void board_irq(void) {
  /* TODO 1: the UART */

  /* TODO 2: the GPIO pins */
}

/* Called by trap_entry for every trap, with the caller-saved registers saved. */
void trap_handler(void) {
  uint32_t cause = read_mcause();
  if (cause == (MCAUSE_INTERRUPT | CAUSE_TIMER))
    tick();
  else if (cause == (MCAUSE_INTERRUPT | CAUSE_BOARD))
    board_irq();
  else
    EXIT = 100 + (cause & 0xFFu);  /* no other trap is expected: stop and name it */
}

int main(void) {
  uart_init(1);                    /* 115200 baud, 8N1 */
  GPIO_DIR = LED_MASK;             /* LEDs 0-7 are outputs */
  GPIO_PULLUP = BTN0;              /* BTN0 switches to ground */
  GPIO_RISE = BTN0;                /* both edges of BTN0 set its flag */
  GPIO_FALL = BTN0;
  GPIO_FLAG = BTN0;                /* clear an old flag before arming */
  GPIO_IE = BTN0;                  /* BTN0's flag requests the interrupt */
  UART_IER = IER_RDA;              /* the UART interrupts on received data */
  debounce_init(&btn);
  write_mtvec(trap_entry);
  MTIMECMP_LO = 0xFFFFFFFFu;       /* Part 19's order: no early tick between the writes */
  MTIMECMP_HI = 0;
  MTIMECMP_LO = MTIME_LO + TICK_US;
  set_mie(MIE_MTIE | MIE_MEIE);
  uart_puts("ready\r\n");
  irq_on();

  uint32_t shown = 0;
  for (;;) {
    /* TODO 4: close the gap between this check and the wfi. */
    if (ring_empty(&rx) && shown == presses)
      wfi();                       /* sleep; after any wake-up, look again */

    int c;
    while ((c = ring_get(&rx)) >= 0)
      uart_putc((char)c);          /* the echo */
    if (shown != presses) {
      shown = presses;
      GPIO_OUT = shown & LED_MASK;
    }
  }
}
