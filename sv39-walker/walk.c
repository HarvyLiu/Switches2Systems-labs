/*
 * walk.c: an Sv39 page-table walk in C, step by step as the RISC-V
 * privileged spec v20260120 describes it: the walk of 11.1.3.2 (Sv32's),
 * "except LEVELS equals 3 and PTESIZE equals 8" (11.1.4.1). The harness
 * (harness.c) supplies the memory through pte_read and pte_write, and
 * records why a walk failed through walk_fault (walk.h says what each takes).
 *
 * A good start: copy the body of your own sv32_walk from Part 22's walk.c
 * here, then change what Sv39 changes.
 *
 *   make test-walk     Bare, the canonical check, three levels, 4 KiB pages,
 *                      2 MiB megapages and 1 GiB gigapages
 *   make test-faults   every fault, with Sv39's new ones
 *   make test-xv6      the real xv6 kernel and user page tables
 *
 * The formats (11.1.4.1):
 *   VA   bits 63:39 must all equal bit 38; VPN[2] bits 38:30, VPN[1] bits
 *        29:21, VPN[0] bits 20:12, the offset bits 11:0
 *   PTE  bits 63:54 must be 0; PPN bits 53:10 (PPN[2] 53:28, PPN[1] 27:19,
 *        PPN[0] 18:10), RSW 9:8, then D A G U X W R V
 *   PA   PPN[2] bits 55:30, PPN[1] bits 29:21, PPN[0] bits 20:12, the offset
 *        bits 11:0: 56 bits
 *   satp MODE bits 63:60 (0 Bare, 8 Sv39), ASID 59:44, PPN 43:0
 */
#include "walk.h"

#define PAGESIZE 4096u /* 2^12 */
#define LEVELS   3
#define PTESIZE  8

/* The page fault for this kind of access (machine.html 2.1.1.15). The
   access faults are 1 (fetch), 5 (load) and 7 (store). */
static int page_fault(char access) {
  return access == 'X' ? 12 : access == 'R' ? 13 : 15;
}

int sv39_walk(const struct walk_in *in, uint64_t va, char access, uint64_t *pa) {
  /*
   * TODO (walk), make test-walk:
   *   - satp.MODE (bits 63:60) = 0 is Bare: the PA is the VA, no PTE is read.
   *   - Before anything is read: bits 63:39 of the VA must all equal bit 38,
   *     or the access is a page fault (step 0, "noncanonical").
   *   - Step 1: a = satp.ppn * PAGESIZE, i = LEVELS - 1.
   *   - Step 2: read the PTE at a + va.vpn[i] * PTESIZE with pte_read.
   *   - Step 4: a leaf has R = 1 or X = 1. If it is a pointer instead, set
   *     i = i - 1 and a = pte.ppn * PAGESIZE, and go back to step 2.
   *   - Step 10: the PA is pte.ppn * PAGESIZE + the offset for a leaf at
   *     level 0. For a superpage (a leaf at level i > 0), the VA's low
   *     12 + 9 * i bits go straight into the PA.
   *
   * TODO (faults), make test-faults: every way a walk can fail, each with
   * return walk_fault(cause, step, reason) (walk.h lists the reasons):
   *   - Step 2: pte_read returns false: an access fault (1, 5 or 7).
   *   - Step 3: V = 0; W = 1 with R = 0; any of bits 63:54 set; a pointer
   *     with D, A or U set.
   *   - Step 4: a pointer at level 0.
   *   - Step 5: a superpage whose PPN fields below level i are not 0.
   *   - Step 6: the U bit: U-mode needs U = 1; S-mode may load and store
   *     on a U = 1 page only with SUM = 1, and never fetches from one.
   *   - Step 8: R for a load (or X, if MXR = 1), W for a store, X for a fetch.
   *   - Step 9: A = 0, or D = 0 for a store. With ad_hw, set them and store
   *     the PTE back with pte_write; under Svade, a page fault.
   */
  (void)in;
  (void)va;
  (void)pa;
  return walk_fault(page_fault(access), 1, "todo");
}
