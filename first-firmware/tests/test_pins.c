/*
 * tests/test_pins.c: tests pins.c on your own computer (not on the chip),
 * built with the sanitizers. make test runs it.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include "../pins.h"

static int failed;

static void check_iomux(unsigned func, unsigned drv, int ie, int pu, int pd, uint32_t want, const char *why) {
  uint32_t got = iomux_value(func, drv, ie, pu, pd);
  if (got == want) {
    printf("PASS  pins: iomux_value(%u, %u, %d, %d, %d) is 0x%08lX: %s\n", func, drv, ie, pu, pd, (unsigned long)got, why);
  } else {
    printf("FAIL  pins: iomux_value(%u, %u, %d, %d, %d) gave 0x%08lX, want 0x%08lX (%s)\n", func, drv, ie, pu, pd,
           (unsigned long)got, (unsigned long)want, why);
    failed++;
  }
}

static void check_out_sel(unsigned signal, int oen_sel, uint32_t want, const char *why) {
  uint32_t got = out_sel_value(signal, oen_sel);
  if (got == want) {
    printf("PASS  pins: out_sel_value(%u, %d) is 0x%08lX: %s\n", signal, oen_sel, (unsigned long)got, why);
  } else {
    printf("FAIL  pins: out_sel_value(%u, %d) gave 0x%08lX, want 0x%08lX (%s)\n", signal, oen_sel,
           (unsigned long)got, (unsigned long)want, why);
    failed++;
  }
}

int main(void) {
  /* checkpoint 1: iomux_value */
  check_iomux(1, 2, 1, 0, 0, 0x1A00u, "MCU_SEL=1 at bits 14:12, FUN_DRV=2 at 11:10, FUN_IE bit 9");
  check_iomux(1, 2, 1, 1, 0, 0x1B00u, "the same with the pull-up, FUN_PU bit 8");
  check_iomux(1, 2, 0, 0, 1, 0x1880u, "no input enable, the pull-down, FUN_PD bit 7");
  check_iomux(4, 3, 0, 0, 0, 0x4C00u, "function 4, drive strength 3");
  check_iomux(0, 0, 0, 0, 0, 0x0000u, "all fields 0");
  check_iomux(1, 0, 5, 0, 0, 0x1200u, "ie is not 0, so FUN_IE is 1: one bit, whatever the int");
  /* checkpoint 2: out_sel_value */
  check_out_sel(128, 0, 0x080u, "OUT_SIMPLE, 128, in bits 7:0: GPIO_OUT drives the pin");
  check_out_sel(6, 1, 0x206u, "U0TXD, 6, with OEN_SEL bit 9");
  check_out_sel(45, 0, 0x02Du, "the LEDC signal, 45");
  check_out_sel(6, 7, 0x206u, "oen_sel is not 0, so OEN_SEL is 1: one bit, whatever the int");
  return failed;
}
