/*
 * walk.h: what your Sv39 page walker (walk.c) and the harness (harness.c)
 * share. Given code: read it, do not change it.
 *
 * Spec facts are from the RISC-V privileged spec v20260120, chapter 11
 * (supervisor.html): satp for a 64-bit machine in 11.1.1.11, the walk in
 * 11.1.3.2 (Sv32's), Sv39's addresses and PTEs in 11.1.4.1, where Sv39's
 * walk is Sv32's "except LEVELS equals 3 and PTESIZE equals 8".
 */
#ifndef WALK_H
#define WALK_H

#include <stdbool.h>
#include <stdint.h>

/* What the walk needs besides the VA: a .sv39 file's satp and mode lines. */
struct walk_in {
  uint64_t satp; /* MODE bits 63:60 (0 Bare, 8 Sv39), ASID bits 59:44, the root table's PPN bits 43:0 */
  char priv;     /* the privilege of the access: 'U' or 'S' */
  bool sum;      /* sstatus.SUM: S-mode loads and stores may use pages with U = 1 */
  bool mxr;      /* sstatus.MXR: loads may also read pages that are only executable */
  bool ad_hw;    /* true: the walk sets A, and D for a store (step 9);
                    false (Svade): A = 0, or D = 0 on a store, is a page fault */
};

/* A PTE's flag bits, bits 7 to 0, as in Sv32; RSW is bits 9:8, the PPN
   bits 53:10 (44 bits), and bits 63:54 must be 0 (11.1.4.1). */
#define PTE_V (1ull << 0)
#define PTE_R (1ull << 1)
#define PTE_W (1ull << 2)
#define PTE_X (1ull << 3)
#define PTE_U (1ull << 4)
#define PTE_G (1ull << 5)
#define PTE_A (1ull << 6)
#define PTE_D (1ull << 7)

/*
 * Yours, in walk.c: translate va for one access, 'R' (a load), 'W' (a
 * store) or 'X' (an instruction fetch), the way 11.1.3.2 does with Sv39's
 * sizes. On success, store the physical address (56 bits) in *pa and return
 * 0. On a fault, return walk_fault(cause, step, reason): the cause is 12, 13
 * or 15 for a page fault (fetch, load, store), 1, 5 or 7 for an access fault.
 */
int sv39_walk(const struct walk_in *in, uint64_t va, char access, uint64_t *pa);

/* The harness's, in harness.c: */

/*
 * Read the 8-byte PTE at the physical address pa into *pte. Returns false if
 * pa is outside the memory the test supplies (its ram line): then reading
 * the PTE fails, and step 2 says that is an access fault. Every PTE read
 * must go through here: the harness counts them to know the leaf's level.
 */
bool pte_read(uint64_t pa, uint64_t *pte);

/* Store a PTE back, for step 9's A and D update (ad_hw only). */
void pte_write(uint64_t pa, uint64_t pte);

/*
 * Say why the walk failed: the step (0, or 2 to 9 of 11.1.3.2) and one
 * reason word, as the .out files spell them:
 *   "noncanonical"   step 0: bits 63:39 of the VA are not all equal to bit
 *                    38 (11.1.4.1; the spec gives this check no number, the
 *                    course calls it step 0: it comes before any PTE read)
 *   "access"         step 2: the PTE cannot be read
 *   "invalid"        step 3: V = 0
 *   "reserved"       step 3: W = 1 with R = 0
 *   "reserved-high"  step 3: any of bits 63:54 set
 *   "reserved-bits"  step 3: a pointer (R = W = X = 0) with D, A or U set
 *   "noleaf"         step 4: a pointer at level 0
 *   "misaligned"     step 5: a superpage whose low PPN fields are not 0
 *   "U"              step 6: the U bit does not allow this privilege
 *   "R", "W", "X"    step 8: the page does not allow this access
 *   "A", "D"         step 9 (Svade): A = 0, or D = 0 on a store
 * Returns cause, so you can write return walk_fault(13, 3, "invalid");
 */
int walk_fault(int cause, int step, const char *reason);

#endif
