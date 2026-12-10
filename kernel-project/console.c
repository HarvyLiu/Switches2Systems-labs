/*
 * console.c: the kernel's own output (given). The kernel runs in M-mode, so
 * it stores to the console device itself. A task cannot: PMP gives it only
 * its own two slots, so it asks the kernel with a system call (ulib.h).
 */
#include "kernel.h"

void kputc(char c) {
  *CONSOLE_OUT = (unsigned char)c;
}

void kputs(const char *s) {
  while (*s != '\0') kputc(*s++);
}

/* n as 0x and 8 hex digits, such as 0x0000002a. */
void kputhex(uint32_t n) {
  kputs("0x");
  for (int shift = 28; shift >= 0; shift -= 4) kputc("0123456789abcdef"[(n >> shift) & 0xf]);
}

/* n in decimal. */
void kputdec(uint32_t n) {
  char digits[10];
  int k = 0;
  do {
    digits[k++] = (char)('0' + n % 10);
    n /= 10;
  } while (n != 0);
  while (k > 0) kputc(digits[--k]);
}

/* Stop the machine: the exit device (Part 17) ends the run with this code. */
void halt(uint32_t code) {
  *EXIT = code;
  for (;;) {
    /* the store above stopped the machine */
  }
}

/*
 * A trap while the kernel itself runs (mtvec = kernel_vec, trap.s). The
 * kernel never runs with interrupts on (mstatus.MIE stays 0), so this is a
 * bug in the kernel: a bad pointer, say. Print why, and stop with code 1.
 */
void kpanic(void) {
  kputs("kernel panic: mcause ");
  kputhex(csr_read(mcause));
  kputs(", mepc ");
  kputhex(csr_read(mepc));
  kputs(", mtval ");
  kputhex(csr_read(mtval));
  kputc('\n');
  halt(1);
}
