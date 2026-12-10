/* watchdog.c: a watchdog we arm ourselves (chip-boot).
 *
 * The program reads why the chip last reset, switches off the watchdogs the
 * ROM leaves running, and then arms one of them, MWDT0, on purpose: if
 * nobody feeds it for 1 s, it resets the chip. It feeds MWDT0 every
 * 250 ms for 1.5 s, then stops feeding and prints a line every 100 ms
 * until the reset comes. After that reset the ROM loads this image again;
 * the program sees reset cause 7 and does not arm the watchdog again.
 *
 * The timeout, the feeding times and "do not arm it again" are the
 * course's own choices. Wiring (diagram.json): only the serial monitor.
 */
#include "c3.h"
#include "wdt.h"
#include "uart0.h"
#include "systimer.h"

#define TIMEOUT_MS    1000u   /* MWDT0 resets the chip 1000 ms after the last feed */
#define FEED_EVERY_MS 250u
#define FEEDS         6u      /* fed at 250, 500, ..., 1500 ms, then never again */
#define ALIVE_EVERY_MS 100u

/* An initialized global: it lives in .data. */
uint32_t data_word = 0x12345678u;

/* Wait until `ms` milliseconds after t0 (now_us() wraps; the subtraction
 * still gives the time since t0). */
static void wait_until_ms(uint32_t t0, uint32_t ms) {
  while (now_us() - t0 < ms * 1000u) { }
}

static uint32_t ms_since(uint32_t t0) {
  return (now_us() - t0) / 1000u;
}

/* MWDT0, stage 0 only: count ticks of 1 ms; after timeout_ms ticks without
 * a feed, reset the system. The register is locked: write the key first,
 * then lock it again with any other value. */
static void mwdt0_arm(uint32_t timeout_ms) {
  TIMG0_WDTWPROTECT = WDT_WKEY;
  TIMG0_WDTCONFIG1 = 40000u << 16;                 /* 40 MHz crystal / 40000 = one tick per ms */
  TIMG0_WDTCONFIG2 = timeout_ms;                   /* stage 0 lasts timeout_ms ticks */
  TIMG0_WDTCONFIG0 = TIMG_WDT_EN | TIMG_WDT_STG0_RESET_SYSTEM
                   | TIMG_WDT_USE_XTAL | TIMG_WDT_CONF_UPDATE_EN;
  TIMG0_WDTFEED = 1;                               /* start counting from 0 */
  TIMG0_WDTWPROTECT = 0;
}

/* Any write to WDTFEED starts stage 0 again from 0. */
static void mwdt0_feed(void) {
  TIMG0_WDTWPROTECT = WDT_WKEY;
  TIMG0_WDTFEED = 1;
  TIMG0_WDTWPROTECT = 0;
}

int main(void) {
  uint32_t cause = RTC_RESET_STATE & 0x3Fu;        /* why the chip last reset: 1 power-on, 7 MWDT0 */
  watchdogs_off();
  systimer_init();
  put_str("\n== chip-boot: a watchdog we arm ourselves ==\n");
  put_str("reset cause ");
  put_dec(cause);
  put_str("\ndata_word at ");
  put_hex((uint32_t)(uintptr_t)&data_word);
  put_str(" = ");
  put_hex(data_word);
  put_str("\n");
  if (cause == 7) {
    put_str("MWDT0 reset the chip. Not arming it again.\n");
    for (;;) { }
  }

  mwdt0_arm(TIMEOUT_MS);
  uint32_t t0 = now_us();
  put_str("MWDT0 armed: it resets the chip ");
  put_dec(TIMEOUT_MS);
  put_str(" ms after the last feed\n");
  for (uint32_t k = 1; k <= FEEDS; k++) {
    wait_until_ms(t0, k * FEED_EVERY_MS);
    mwdt0_feed();
    put_str("  fed at ");
    put_dec(ms_since(t0));
    put_str(" ms\n");
  }
  uint32_t last = FEEDS * FEED_EVERY_MS;
  put_str("stopped feeding\n");
  for (uint32_t k = 0;; k++) {
    wait_until_ms(t0, last + ALIVE_EVERY_MS / 2u + k * ALIVE_EVERY_MS);
    put_str("  alive at ");
    put_dec(ms_since(t0));
    put_str(" ms\n");
  }
}
