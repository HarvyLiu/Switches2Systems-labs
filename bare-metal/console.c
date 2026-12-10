/*
 * console.c: talk to the course machine's devices from C.
 *
 * The devices are memory-mapped (the course's own map, as in Part 16):
 *   0xFFFF0000  CONSOLE_OUT  store a byte: it is printed
 *   0xFFFF0004  KEY_STATUS   bit 0 is 1 while a key is waiting
 *   0xFFFF0008  KEY_DATA     load: the key's code (and the key is removed)
 *
 * To C, an address is just a number. Casting it to a pointer type lets you
 * store to it with *. But the compiler thinks that pointer points at
 * ordinary memory. Look at what it makes of stars() and hi() at -O0 and
 * -O2:
 *
 *   make asm
 *
 * TODO (mmio-from-c): make the device pointers below volatile, run
 * make asm again, and then make test-mmio.
 */
#include "console.h"

#define CONSOLE_OUT ((char *)0xFFFF0000)
#define KEY_STATUS  ((uint32_t *)0xFFFF0004)
#define KEY_DATA    ((uint32_t *)0xFFFF0008)

void put_char(char c) {
  *CONSOLE_OUT = c;
}

void put_str(const char *s) {
  while (*s != '\0') {
    put_char(*s);
    s++;
  }
}

/* n as 0x and 8 hex digits, such as 0x0000002a. */
void put_hex(uint32_t n) {
  put_str("0x");
  for (int shift = 28; shift >= 0; shift -= 4) {
    put_char("0123456789abcdef"[(n >> shift) & 0xF]);
  }
}

/* Wait for a key, then return it. */
char get_key(void) {
  while ((*KEY_STATUS & 1) == 0) {
    /* nothing: just ask again */
  }
  return (char)*KEY_DATA;
}

/* Three stars: three stores to the console. */
void stars(void) {
  for (int i = 0; i < 3; i++) {
    *CONSOLE_OUT = '*';
  }
}

/* Two different stores to the same address. */
void hi(void) {
  *CONSOLE_OUT = 'h';
  *CONSOLE_OUT = 'i';
}
