/*
 * main.c: the reaction game on the ESP32-C3 (the course's design).
 *
 * Press the button: the red LED lights for a random 1 to 3 s, then the
 * green one. Press again as fast as you can: the time from green to your
 * press goes out on the UART and onto the SSD1306, with the best time so
 * far. A press while the LED is still red is "too soon"; no press within
 * 1 s of green is "too slow".
 *
 * Three interrupts, through the chip's interrupt matrix (board.c), feed
 * the main loop; the loop itself never waits for anything:
 *   ID_GPIO  every edge of the button        -> debounce_edge()
 *   ID_TICK  every 10 ms                     -> debounce_tick(), s.ticks
 *   ID_UART  a byte arrived from the terminal -> the ring buffer rx
 *
 * MWDT0 resets the chip if the main loop stops feeding it for 2 s. Type
 * h in the terminal to make the main loop stop (on purpose) and watch.
 */
#include "c3.h"
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"
#include "board.h"
#include "debounce.h"
#include "ring.h"
#include "screen.h"
#include "play.h"

static struct shared s;        /* the handler's news for the main loop */
static struct debounce db;     /* the button's debounce: only the handler uses it */
static struct ring rx;         /* bytes from the terminal: the handler puts, main gets */
static struct play pl;         /* the game: only the main loop uses it */

__attribute__((interrupt("machine"))) void trap_interrupt(void) {
  uint32_t cause;
  __asm__ volatile ("csrr %0, mcause" : "=r"(cause));
  uint32_t id = cause & 0x1Fu;
  if (id == ID_GPIO) {
    uint32_t status = GPIO_STATUS;
    GPIO_STATUS_W1TC = status;                  /* acknowledge every pin's edge */
    if (status & (1u << BTN_PIN)) debounce_edge(&db, now_ms());
  } else if (id == ID_TICK) {
    SYSTIMER_INT_CLR = 1u;                      /* acknowledge alarm 0 */
    s.ticks++;
    uint32_t began;
    if (debounce_tick(&db, now_ms(), button_level(), &began)) {
      s.began = began;
      s.settled = now_ms();
      s.press = 1;
    }
  } else if (id == ID_UART) {
    while ((UART0_STATUS & UART_FIFO_CNT_V) != 0)   /* RXFIFO_CNT: bytes waiting */
      ring_put(&rx, (uint8_t)(UART0_FIFO & 0xFFu));
    UART0_INT_CLR = UART_RXFIFO_FULL;
  }
}

__attribute__((interrupt("machine"))) void trap_exception(void) {
  uint32_t cause, epc;
  __asm__ volatile ("csrr %0, mcause" : "=r"(cause));
  __asm__ volatile ("csrr %0, mepc" : "=r"(epc));
  put_str("exception: mcause = "); put_hex(cause); put_str(", mepc = "); put_hex(epc); put_str("\n");
  for (;;) { }
}

int main(void) {
  uint32_t cause = RTC_RESET_STATE & 0x3Fu;     /* why the chip last reset: 1 power-on, 7 MWDT0 */
  watchdogs_off();
  systimer_init();
  put_str("\n== reaction game ==\nreset cause ");
  put_dec(cause);
  put_str("\n");
  if (cause == 7) put_str("MWDT0 reset the chip: the main loop had stopped feeding it\n");

  board_init();                                 /* interrupts still off */
  debounce_init(&db, now_ms(), button_level());
  play_init(&pl, now_ms());
  screen_init();
  screen_show(&pl.g, EV_NONE);
  irq_on();

  put_str("press the button to start a round; type h to hang the main loop\n");
  wdt_arm(WDT_TIMEOUT_MS);
  put_str("MWDT0 armed: 2000 ms, fed only by the main loop\n");
  for (;;) {
    int c = ring_get(&rx);
    if (c >= ' ' && c <= '~') {
      put_str("typed '");
      put_char((char)c);
      put_str("'\n");
    }
    if (c == 'h') {
      put_str("hang: the main loop stops here; the interrupts still run\n");
      for (;;) { }
    }
    play_step(&pl, &s);
  }
}
