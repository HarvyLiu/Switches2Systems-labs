/*
 * tests/test_route.c: tests route.c on your own computer (not on the chip),
 * built with the sanitizers. make test runs it.
 *
 * route.c writes the chip's registers at their real addresses (c3.h). On
 * this computer, those addresses are free memory, so the test asks Linux
 * (mmap) for two 4 KiB pages exactly there: the GPIO registers at
 * 0x60004000 and the IO MUX registers at 0x60009000. It fills both with 0,
 * calls a function from route.c, and then reads every word back: the words
 * that should change, and the ones that should not. A write anywhere else
 * stops the test with a crash report.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#define _DEFAULT_SOURCE   /* for MAP_FIXED_NOREPLACE */
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "../c3.h"
#include "../pins.h"
#include "../route.h"

#define GPIO_PAGE  0x60004000u
#define IOMUX_PAGE 0x60009000u
#define PAGE       4096u

static int failed;

static int map_page(uint32_t addr) {
  void *want = (void *)(uintptr_t)addr;
  void *p = mmap(want, PAGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
  return p == want;
}

static void clear_pages(void) {
  memset((void *)(uintptr_t)GPIO_PAGE, 0, PAGE);
  memset((void *)(uintptr_t)IOMUX_PAGE, 0, PAGE);
}

/* The words a call should leave: address and value. Every other word stays 0. */
/* With some_of not 0, the word passes if it has one or more of those bits
 * and no others (value is then only what the FAIL line shows). */
struct want { uint32_t addr; uint32_t value; const char *name; uint32_t some_of; };

/* Checks the two pages after `call`: the first wrong word gives a FAIL. */
static void check_words(const char *call, const struct want *w, unsigned n, const char *why) {
  for (unsigned i = 0; i < n; i++) {
    uint32_t got = REG(w[i].addr);
    int ok = w[i].some_of ? (got & w[i].some_of) != 0 && (got & ~w[i].some_of) == 0 : got == w[i].value;
    if (!ok) {
      printf("FAIL  route: %s left %s = 0x%08lX, want 0x%08lX (%s)\n", call, w[i].name, (unsigned long)got,
             (unsigned long)w[i].value, why);
      failed++;
      return;
    }
  }
  const uint32_t pages[] = { GPIO_PAGE, IOMUX_PAGE };
  for (unsigned p = 0; p < 2; p++) {
    for (uint32_t a = pages[p]; a < pages[p] + PAGE; a += 4) {
      int listed = 0;
      for (unsigned i = 0; i < n; i++) if (w[i].addr == a) listed = 1;
      if (!listed && REG(a) != 0) {
        printf("FAIL  route: %s also wrote 0x%08lX at 0x%08lX (only %s should change)\n", call,
               (unsigned long)REG(a), (unsigned long)a, why);
        failed++;
        return;
      }
    }
  }
  printf("PASS  route: %s writes %s\n", call, why);
}

#define ADDR(reg) ((uint32_t)(uintptr_t)&(reg))

int main(void) {
  if (!map_page(GPIO_PAGE) || !map_page(IOMUX_PAGE)) {
    printf("FAIL  route: the test could not place the register blocks at 0x60004000 and 0x60009000\n");
    return 1;
  }

  /* checkpoint 3: pin_output */
  clear_pages();
  pin_output(3, OUT_SIMPLE);
  const struct want led[] = {
    { ADDR(GPIO_FUNC_OUT_SEL(3)), 0x080u, "GPIO_FUNC_OUT_SEL(3)", 0 },
    { ADDR(GPIO_ENABLE_W1TS), 1u << 3, "GPIO_ENABLE_W1TS", 0 },
    { ADDR(IO_MUX(3)), 0x1A00u, "IO_MUX(3)", 0 },
  };
  check_words("pin_output(3, OUT_SIMPLE)", led, 3,
              "OUT_SEL 128 with OEN_SEL 0, enable bit 3, IO_MUX iomux_value(1, 2, 1, 0, 0)");

  clear_pages();
  pin_output(7, SIG_U0TXD);
  const struct want tx[] = {
    { ADDR(GPIO_FUNC_OUT_SEL(7)), 0x206u, "GPIO_FUNC_OUT_SEL(7)", 0 },
    { ADDR(GPIO_ENABLE_W1TS), 1u << 7, "GPIO_ENABLE_W1TS", 0 },
    { ADDR(IO_MUX(7)), 0x1A00u, "IO_MUX(7)", 0 },
  };
  check_words("pin_output(7, SIG_U0TXD)", tx, 3,
              "OUT_SEL 6 with OEN_SEL 1, enable bit 7, IO_MUX iomux_value(1, 2, 1, 0, 0)");

  clear_pages();
  pin_output(21, 45);
  const struct want ledc[] = {
    { ADDR(GPIO_FUNC_OUT_SEL(21)), 0x22Du, "GPIO_FUNC_OUT_SEL(21)", 0 },
    { ADDR(GPIO_ENABLE_W1TS), 1u << 21, "GPIO_ENABLE_W1TS", 0 },
    { ADDR(IO_MUX(21)), 0x1A00u, "IO_MUX(21)", 0 },
  };
  check_words("pin_output(21, 45)", ledc, 3,
              "OUT_SEL 45 with OEN_SEL 1, enable bit 21, IO_MUX iomux_value(1, 2, 1, 0, 0)");

  /* checkpoint 4: route_pins. Here GPIO_ENABLE_W1TS keeps only the last word
   * written to it (on the chip, each write sets bits), so it may hold bit 3,
   * bit 7 or both; the OUT_SEL and IO_MUX words show both pins were routed. */
  clear_pages();
  route_pins();
  const struct want both[] = {
    { ADDR(GPIO_OUT_W1TC), 1u << 3, "GPIO_OUT_W1TC", 0 },
    { ADDR(GPIO_FUNC_OUT_SEL(3)), 0x080u, "GPIO_FUNC_OUT_SEL(3)", 0 },
    { ADDR(IO_MUX(3)), 0x1A00u, "IO_MUX(3)", 0 },
    { ADDR(GPIO_FUNC_OUT_SEL(7)), 0x206u, "GPIO_FUNC_OUT_SEL(7)", 0 },
    { ADDR(IO_MUX(7)), 0x1A00u, "IO_MUX(7)", 0 },
    { ADDR(GPIO_ENABLE_W1TS), (1u << 3) | (1u << 7), "GPIO_ENABLE_W1TS", (1u << 3) | (1u << 7) },
  };
  check_words("route_pins()", both, 6, "the LED on GPIO3, then UART0's TX (SIG_U0TXD) on GPIO7 as well");
  return failed;
}
