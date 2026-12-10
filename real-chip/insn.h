/* insn.h: reading RV32IMC machine code and the ESP32-C3's trap numbers
 * (insn.c). Pure logic: no registers, so it runs on your own computer. */
#ifndef INSN_H
#define INSN_H

#include <stddef.h>
#include <stdint.h>

/* How many bytes long is the instruction whose first (lowest) 16 bits
 * are `first`? 2 or 4. */
int insn_len(uint16_t first);

struct insn_counts {
  uint32_t c16;    /* 16-bit (compressed) instructions */
  uint32_t c32;    /* 32-bit instructions */
  uint32_t zero;   /* 16-bit words that are 0x0000: padding, not instructions */
};

/* Walk n bytes of machine code (little-endian, as the chip stores it)
 * from the start, one instruction at a time, and count them. */
void count_insns(const uint8_t *code, size_t n, struct insn_counts *c);

/* Where the CPU jumps for CPU interrupt `id` (0 = exceptions), given the
 * value mtvec reads (vectored mode). */
uint32_t vector_addr(uint32_t mtvec, unsigned id);

/* The CPU interrupt ID in an mcause value, and whether it was an interrupt
 * at all (1) or an exception (0). */
unsigned mcause_id(uint32_t mcause);
int mcause_is_interrupt(uint32_t mcause);

#endif
