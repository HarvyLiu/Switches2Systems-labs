/*
 * tests/test_insn.c: tests insn.c on your own computer (not on the chip),
 * built with the sanitizers. make test runs it as
 *   tests/test_insn irq.text.bin <16-bit count> <32-bit count>
 * where the two counts come from objdump -d on irq.elf.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include <stdlib.h>
#include "../insn.h"

static int failed;

static void report(int ok, const char *topic, const char *msg) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, msg);
  if (!ok) failed++;
}

/* checkpoint 1: one instruction's length from its first 16 bits */
static void check_len(void) {
  static const struct { uint16_t h; int want; const char *what; } t[] = {
    { 0x4501, 2, "bits 1:0 are 01, so 16-bit" },     /* li a0,0 (c.li) */
    { 0x8082, 2, "bits 1:0 are 10, so 16-bit" },     /* ret (c.jr ra) */
    { 0x4398, 2, "bits 1:0 are 00, so 16-bit" },     /* lw a4,0(a5) (c.lw) */
    { 0x0513, 4, "bits 1:0 are 11, so 32-bit" },     /* low half of li a0,0 (addi, 0x00000513) */
    { 0x06b3, 4, "bits 1:0 are 11, so 32-bit" },     /* low half of add a3,a0,a1 (0x00b506b3) */
  };
  char msg[160];
  for (size_t i = 0; i < sizeof t / sizeof t[0]; i++) {
    int got = insn_len(t[i].h);
    if (got != t[i].want) {
      snprintf(msg, sizeof msg, "insn_len(0x%04x) gave %d, want %d (%s)", t[i].h, got, t[i].want, t[i].what);
      report(0, "insn", msg);
      return;
    }
  }
  report(1, "insn", "insn_len tells 16-bit from 32-bit by bits 1:0");
}

/* checkpoint 2: walking machine code, on a few bytes and on irq.text.bin */
static void check_count(const char *file, unsigned want16, unsigned want32) {
  char msg[200];
  /* li a0,0 | add a3,a0,a1 | (a zero word) | ret */
  static const uint8_t small[] = { 0x01, 0x45, 0xb3, 0x06, 0xb5, 0x00, 0x00, 0x00, 0x82, 0x80 };
  struct insn_counts c;
  count_insns(small, sizeof small, &c);
  if (c.c16 != 2 || c.c32 != 1 || c.zero != 1) {
    snprintf(msg, sizeof msg, "count_insns on 01 45 b3 06 b5 00 00 00 82 80 gave %u 16-bit, %u 32-bit, %u zero words; want 2, 1, 1",
             (unsigned)c.c16, (unsigned)c.c32, (unsigned)c.zero);
    report(0, "count", msg);
    return;
  }
  FILE *f = fopen(file, "rb");
  if (!f) { snprintf(msg, sizeof msg, "cannot open %s (make builds it)", file); report(0, "count", msg); return; }
  static uint8_t code[256 * 1024];
  size_t n = fread(code, 1, sizeof code, f);
  fclose(f);
  count_insns(code, n, &c);
  unsigned want_zero = (unsigned)(n / 2) - want16 - 2u * want32;
  if (c.c16 != want16 || c.c32 != want32 || c.zero != want_zero) {
    snprintf(msg, sizeof msg, "count_insns on %s gave %u 16-bit, %u 32-bit, %u zero words; objdump -d says %u 16-bit, %u 32-bit (so %u zero words)",
             file, (unsigned)c.c16, (unsigned)c.c32, (unsigned)c.zero, want16, want32, want_zero);
    report(0, "count", msg);
    return;
  }
  snprintf(msg, sizeof msg, "count_insns agrees with objdump -d on %s (%u 16-bit, %u 32-bit)", file, want16, want32);
  report(1, "count", msg);
}

/* checkpoint 3: the vector table and mcause */
static void check_vector(void) {
  static const struct { uint32_t mtvec; unsigned id; uint32_t want; } v[] = {
    { 0x40380101u, 0, 0x40380100u }, { 0x40380101u, 2, 0x40380108u },
    { 0x40380101u, 5, 0x40380114u }, { 0x40380101u, 31, 0x4038017Cu },
    { 0x40381201u, 1, 0x40381204u },
  };
  char msg[160];
  for (size_t i = 0; i < sizeof v / sizeof v[0]; i++) {
    uint32_t got = vector_addr(v[i].mtvec, v[i].id);
    if (got != v[i].want) {
      snprintf(msg, sizeof msg, "vector_addr(0x%08x, %u) gave 0x%08x, want 0x%08x",
               (unsigned)v[i].mtvec, v[i].id, (unsigned)got, (unsigned)v[i].want);
      report(0, "vector", msg);
      return;
    }
  }
  static const struct { uint32_t mcause; unsigned id; int irq; } m[] = {
    { 0x80000002u, 2, 1 }, { 0x80000005u, 5, 1 }, { 0x8000001Fu, 31, 1 }, { 0x00000002u, 2, 0 },
  };
  for (size_t i = 0; i < sizeof m / sizeof m[0]; i++) {
    unsigned id = mcause_id(m[i].mcause);
    int irq = mcause_is_interrupt(m[i].mcause);
    if (id != m[i].id || irq != m[i].irq) {
      snprintf(msg, sizeof msg, "mcause 0x%08x gave mcause_id %u and mcause_is_interrupt %d, want %u and %d",
               (unsigned)m[i].mcause, id, irq, m[i].id, m[i].irq);
      report(0, "vector", msg);
      return;
    }
  }
  report(1, "vector", "vector_addr, mcause_id and mcause_is_interrupt");
}

int main(int argc, char **argv) {
  if (argc != 4) { fprintf(stderr, "usage: %s irq.text.bin <16-bit> <32-bit>\n", argv[0]); return 2; }
  check_len();
  check_count(argv[1], (unsigned)strtoul(argv[2], NULL, 10), (unsigned)strtoul(argv[3], NULL, 10));
  check_vector();
  return failed;
}
