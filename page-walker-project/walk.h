/*
 * walk.h: what your page walker (walk.c) and the harness (harness.c) share.
 * Given code: read it, do not change it.
 *
 * Spec facts are from the RISC-V privileged spec v20260120, section 11.1
 * (supervisor.html, the HTML's numbering): satp in 11.1.1.11, the Sv32 VA,
 * PA and PTE formats in 11.1.3.1, the walk in 11.1.3.2.
 */
#ifndef WALK_H
#define WALK_H

#include <stdbool.h>
#include <stdint.h>

/* What the walk needs besides the VA: a .sv32 file's satp and mode lines. */
struct walk_in {
  uint32_t satp; /* MODE bit 31 (0 Bare, 1 Sv32), ASID bits 30:22, the root table's PPN bits 21:0 */
  char priv;     /* the privilege of the access: 'U' or 'S' */
  bool sum;      /* mstatus.SUM: S-mode loads and stores may use pages with U = 1 */
  bool mxr;      /* mstatus.MXR: loads may also read pages that are only executable */
  bool ad_hw;    /* true: the walk sets A, and D for a store (step 9);
                    false (Svade): A = 0, or D = 0 on a store, is a page fault */
};

/* A PTE's flag bits, bits 7 to 0 (11.1.3.1); RSW is bits 9:8, the PPN 31:10. */
#define PTE_V (1u << 0)
#define PTE_R (1u << 1)
#define PTE_W (1u << 2)
#define PTE_X (1u << 3)
#define PTE_U (1u << 4)
#define PTE_G (1u << 5)
#define PTE_A (1u << 6)
#define PTE_D (1u << 7)

/*
 * Yours, in walk.c: translate va for one access, 'R' (a load), 'W' (a
 * store) or 'X' (an instruction fetch), the way the spec's 11.1.3.2 does.
 * On success, store the physical address (34 bits) in *pa and return 0.
 * On a fault, return walk_fault(cause, step, reason): the cause is 12, 13 or
 * 15 for a page fault (fetch, load, store), 1, 5 or 7 for an access fault.
 */
int sv32_walk(const struct walk_in *in, uint32_t va, char access, uint64_t *pa);

/* The harness's, in harness.c: */

/*
 * Read the PTE at the physical address pa into *pte. Returns false if pa is
 * outside the memory the test supplies (its ram line): then reading the PTE
 * fails, and step 2 says that is an access fault. Every PTE read must go
 * through here: the harness counts them to know the leaf's level.
 */
bool pte_read(uint64_t pa, uint32_t *pte);

/* Store a PTE back, for step 9's A and D update (ad_hw only). */
void pte_write(uint64_t pa, uint32_t pte);

/*
 * Say why the walk failed: the step of 11.1.3.2 (2 to 9) and one reason
 * word, as the .out files spell them:
 *   "access"         step 2: the PTE cannot be read
 *   "invalid"        step 3: V = 0
 *   "reserved"       step 3: W = 1 with R = 0
 *   "reserved-bits"  step 3: a pointer (R = W = X = 0) with D, A or U set
 *   "noleaf"         step 4: a pointer at level 0
 *   "misaligned"     step 5: a megapage whose PPN[0] is not 0
 *   "U"              step 6: the U bit does not allow this privilege
 *   "R", "W", "X"    step 8: the page does not allow this access
 *   "A", "D"         step 9 (Svade): A = 0, or D = 0 on a store
 * Returns cause, so you can write return walk_fault(13, 3, "invalid");
 */
int walk_fault(int cause, int step, const char *reason);

#endif
