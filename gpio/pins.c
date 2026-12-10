/*
 * pins.c: change one pin's bit in a register value (pins.h).
 *
 * TODO checkpoint 1: write the three functions. Each returns value with
 * one bit changed, and every other bit kept. make test-pins tries them.
 */
#include "pins.h"

uint32_t with_pin_set(uint32_t value, unsigned pin) {
  (void)pin;
  return value;
}

uint32_t with_pin_cleared(uint32_t value, unsigned pin) {
  (void)pin;
  return value;
}

uint32_t with_pin_toggled(uint32_t value, unsigned pin) {
  (void)pin;
  return value;
}
