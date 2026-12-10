/*
 * hello.c: one variable of each kind, so hello.map shows where each
 * section went (make, then look in hello.map):
 *   greeting  const, with a value      .rodata
 *   counter   with a starting value    .data (gcc uses .sdata for small ones)
 *   zeros     no starting value        .bss  (.sbss for small ones):
 *                                      start.s zeroes it
 */
#include <stdint.h>
#include "console.h"

const char greeting[] = "Hello from bare-metal C\n";
int counter = 41;
uint32_t zeros[4];

int main(void) {
  put_str(greeting);

  counter++;
  put_str("counter = ");
  put_hex((uint32_t)counter);
  put_char('\n');

  put_str("zeros =");
  for (int i = 0; i < 4; i++) {
    put_char(' ');
    put_hex(zeros[i]);
  }
  put_char('\n');

  /* gcc fills this array with zeros by calling memset (from mem.c),
   * although this program never calls memset itself. Then the first
   * counter elements get squares; the next one is still 0. */
  int squares[64] = {0};
  for (int i = 0; i < counter; i++) squares[i] = i * i;
  put_str("squares[41] = ");
  put_hex((uint32_t)squares[counter - 1]);
  put_str(", squares[42] = ");
  put_hex((uint32_t)squares[counter]);
  put_char('\n');
  return 0;
}
