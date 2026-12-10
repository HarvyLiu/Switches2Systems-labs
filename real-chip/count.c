/* count.c: runs on your own computer (make count). It reads a file of raw
 * machine code, such as irq.text.bin (the .text section of irq.elf, cut
 * out by objcopy), and prints what count_insns finds in it. */
#include <stdio.h>
#include <stdlib.h>
#include "insn.h"

int main(int argc, char **argv) {
  if (argc != 2) { fprintf(stderr, "usage: %s file.bin\n", argv[0]); return 2; }
  FILE *f = fopen(argv[1], "rb");
  if (!f) { perror(argv[1]); return 2; }
  static uint8_t code[256 * 1024];
  size_t n = fread(code, 1, sizeof code, f);
  fclose(f);
  struct insn_counts c;
  count_insns(code, n, &c);
  printf("count_insns: %u bytes: %u 16-bit, %u 32-bit, %u zero words\n",
         (unsigned)n, (unsigned)c.c16, (unsigned)c.c32, (unsigned)c.zero);
  return 0;
}
