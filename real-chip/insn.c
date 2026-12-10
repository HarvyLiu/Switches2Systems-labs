/* insn.c: your code for the real-chip lab. make test checks it, and
 * make count runs count_insns on the chip program's own machine code. */
#include "insn.h"

/* TODO checkpoint 1: return 2 or 4, from the bits of the first 16. */
int insn_len(uint16_t first) {
  (void)first;
  return 4;   /* true on the course's RV32IM machine */
}

/* TODO checkpoint 2: this walker works once insn_len does, except for one
 * kind of 16-bit word that is not an instruction at all: count it in
 * c->zero and step over it. */
void count_insns(const uint8_t *code, size_t n, struct insn_counts *c) {
  c->c16 = c->c32 = c->zero = 0;
  size_t i = 0;
  while (i + 2 <= n) {
    uint16_t h = (uint16_t)(code[i] | (code[i + 1] << 8));   /* little-endian */
    int len = insn_len(h);
    if (len == 2) c->c16++;
    else c->c32++;
    i += (size_t)len;
  }
}

/* TODO checkpoint 3: vector_addr, mcause_id and mcause_is_interrupt. */
uint32_t vector_addr(uint32_t mtvec, unsigned id) {
  (void)mtvec;
  (void)id;
  return 0;
}

unsigned mcause_id(uint32_t mcause) {
  (void)mcause;
  return 0;
}

int mcause_is_interrupt(uint32_t mcause) {
  (void)mcause;
  return 0;
}
