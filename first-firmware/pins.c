/* pins.c: the values for a pin's IO MUX and GPIO matrix registers.
 * Pure logic: it returns numbers and writes no registers (route.c does). */
#include "pins.h"

uint32_t iomux_value(unsigned func, unsigned drv, int ie, int pu, int pd) {
  /* TODO (checkpoint 1): put each field in its place (pins.h says where). */
  (void)func; (void)drv; (void)ie; (void)pu; (void)pd;
  return 0;
}

uint32_t out_sel_value(unsigned signal, int oen_sel) {
  /* TODO (checkpoint 2): the signal in bits 7:0, OEN_SEL in bit 9. */
  (void)signal; (void)oen_sel;
  return 0;
}
