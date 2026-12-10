/*
 * tests/test_pins.c: tests pins.c on your own computer (not on the board),
 * built with the sanitizers. make test runs it.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include "../pins.h"

static int failed;

/* One call: what it gave, what it should give, and why. */
static void check(const char *fn, uint32_t value, unsigned pin, uint32_t got, uint32_t want, const char *why) {
  if (got == want) {
    printf("PASS  pins: %s(0x%08lX, %u) is 0x%08lX: %s\n", fn, (unsigned long)value, pin, (unsigned long)got, why);
  } else {
    printf("FAIL  pins: %s(0x%08lX, %u) gave 0x%08lX, want 0x%08lX (%s)\n", fn, (unsigned long)value, pin,
           (unsigned long)got, (unsigned long)want, why);
    failed++;
  }
}

/* Every pin 0-15 on a few values: exactly that pin's bit may change. */
static void check_others_kept(void) {
  static const uint32_t values[] = { 0x00000000u, 0xFFFFFFFFu, 0x000000F0u, 0x0000A5A5u, 0x12345678u };
  for (unsigned v = 0; v < sizeof values / sizeof values[0]; v++) {
    for (unsigned pin = 0; pin < 16; pin++) {
      uint32_t value = values[v], bit = 1u << pin;
      struct { const char *fn; uint32_t got, want; } calls[] = {
        { "with_pin_set", with_pin_set(value, pin), value | bit },
        { "with_pin_cleared", with_pin_cleared(value, pin), value & ~bit },
        { "with_pin_toggled", with_pin_toggled(value, pin), value ^ bit },
      };
      for (unsigned c = 0; c < 3; c++) {
        if (calls[c].got != calls[c].want) {
          printf("FAIL  pins: %s(0x%08lX, %u) gave 0x%08lX, want 0x%08lX (only bit %u may change)\n", calls[c].fn,
                 (unsigned long)value, pin, (unsigned long)calls[c].got, (unsigned long)calls[c].want, pin);
          failed++;
          return;
        }
      }
    }
  }
  printf("PASS  pins: all three change only their own pin's bit, for pins 0-15\n");
}

int main(void) {
  check("with_pin_set", 0x000000F0u, 0, with_pin_set(0x000000F0u, 0), 0x000000F1u, "pin 0 set, pins 4-7 kept");
  check("with_pin_set", 0x00000001u, 0, with_pin_set(0x00000001u, 0), 0x00000001u, "a set pin stays set");
  check("with_pin_set", 0x00000000u, 9, with_pin_set(0x00000000u, 9), 0x00000200u, "pin 9 is bit 9");
  check("with_pin_cleared", 0x000000F1u, 0, with_pin_cleared(0x000000F1u, 0), 0x000000F0u, "pin 0 cleared, pins 4-7 kept");
  check("with_pin_cleared", 0x000000F0u, 0, with_pin_cleared(0x000000F0u, 0), 0x000000F0u, "a clear pin stays clear");
  check("with_pin_toggled", 0x000000F0u, 0, with_pin_toggled(0x000000F0u, 0), 0x000000F1u, "pin 0 goes from 0 to 1");
  check("with_pin_toggled", 0x000000F1u, 0, with_pin_toggled(0x000000F1u, 0), 0x000000F0u, "pin 0 goes from 1 to 0");
  check_others_kept();
  return failed;
}
