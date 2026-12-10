/*
 * walk.c: an Sv32 page-table walk in C, step by step as the RISC-V
 * privileged spec v20260120 describes it in 11.1.3.2 (supervisor.html, the
 * HTML's numbering). The harness (harness.c) supplies the memory through
 * pte_read and pte_write, and records why a walk failed through walk_fault
 * (walk.h says what each takes).
 *
 *   make test-walk        Bare, the two-level walk, megapages, 34-bit PAs
 *   make test-faults      every fault, U/SUM/MXR, and the A and D bits
 *   make test-generated   seeded cases, and QEMU's case set
 *
 * The formats (11.1.3.1):
 *   VA   VPN[1] bits 31:22, VPN[0] bits 21:12, the offset bits 11:0
 *   PTE  PPN[1] bits 31:20, PPN[0] bits 19:10, RSW 9:8, then D A G U X W R V
 *   PA   PPN[1] bits 33:22, PPN[0] bits 21:12, the offset bits 11:0: 34
 *        bits, so it needs a uint64_t (and so does a PTE's address)
 */
#include "walk.h"

#define PAGESIZE 4096u /* 2^12 */
#define LEVELS   2
#define PTESIZE  4

/* The page fault for this kind of access (machine.html 2.1.1.15). The
   access faults are 1 (fetch), 5 (load) and 7 (store). */
static int page_fault(char access) {
  return access == 'X' ? 12 : access == 'R' ? 13 : 15;
}

int sv32_walk(const struct walk_in *in, uint32_t va, char access, uint64_t *pa) {
  /*
   * TODO (walk), make test-walk:
   *   - satp.MODE (bit 31) = 0 is Bare: the PA is the VA, no PTE is read.
   *   - Step 1: a = satp.ppn * PAGESIZE, i = LEVELS - 1.
   *   - Step 2: read the PTE at a + va.vpn[i] * PTESIZE with pte_read.
   *   - Step 4: a leaf has R = 1 or X = 1. If it is a pointer instead, set
   *     i = i - 1 and a = pte.ppn * PAGESIZE, and go back to step 2.
   *   - Step 10: the PA is pte.ppn * PAGESIZE + the offset; for a
   *     megapage (a leaf at level 1), PPN[0] comes from the VA's VPN[0].
   *
   * TODO (faults), make test-faults: every way a walk can fail, each with
   * return walk_fault(cause, step, reason) (walk.h lists the reasons):
   *   - Step 2: pte_read returns false: an access fault (1, 5 or 7).
   *   - Step 3: V = 0; W = 1 with R = 0; a pointer with D, A or U set.
   *   - Step 4: a pointer at level 0.
   *   - Step 5: a megapage whose PPN[0] is not 0.
   *   - Step 6: the U bit: U-mode needs U = 1; S-mode may load and store
   *     on a U = 1 page only with SUM = 1, and never fetches from one.
   *   - Step 8: R for a load (or X, if MXR = 1), W for a store, X for a fetch.
   *   - Step 9: A = 0, or D = 0 for a store. With ad_hw, set them and store
   *     the PTE back with pte_write; under Svade, a page fault.
   */
  (void)in;
  (void)va;
  (void)pa;
  return walk_fault(page_fault(access), 0, "todo");
}
