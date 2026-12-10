/*
 * user.c: Part 21 (kernel-project), U-mode and PMP, as the course's browser
 * simulator has them on a machine with U-mode. ./emu -u turns them on
 * (c->has_user); without -u the machine stays the one of Part 19, so every
 * older test image still passes. The facts are from the RISC-V privileged
 * spec v20260120 (machine.html and priv-csrs.html, with the HTML's section
 * numbers); the choices marked "course" are this machine's own.
 *
 * The first step: add user.c to SRCS in the Makefile, after trap.c. Then
 * make test runs three more checkpoints after check-timer, each with -u and
 * with its own TODOs here:
 *   make check-user     TODO user:  the privilege level, mret and traps,
 *                                   the CSR check and the new CSRs
 *   make check-pmp      TODO pmp:   PMP, its CSRs' rules and its checks
 *   make check-kernel   the course kernel on your emulator: nothing new
 *                                   to write if the first two pass
 * cpu.h has the CSR numbers, the bits and Cpu's new fields. The calls into
 * this file from trap.c, exec.c, mem.c and main.c are yours to add; the
 * chapter shows where each one goes.
 *
 * The rules this file keeps:
 * - The privilege level (c->priv) is U (0) or M (3), M at reset. A trap
 *   saves it in MPP and goes to M; mret goes to the level in MPP, sets MPP
 *   to U, the least-privileged mode, and clears MPRV when that level is not
 *   M (2.1.1.6.1). mret in U-mode is illegal (2.1.3.2), and so is wfi
 *   (course: the spec makes it optional, 2.1.3.3).
 * - A CSR's number has the lowest level that may use it in bits 9:8
 *   (priv-csrs.html 1.1.1). Every CSR here is an M-mode one.
 * - MPP holds only U and M; writing 1 or 2 keeps the old value (course, as
 *   QEMU does). MPRV and TW are stored. MPP reads M at reset (course; the
 *   spec leaves it unspecified, 2.1.4), so mstatus reads 0x1800, as in
 *   Part 19.
 * - PMP (2.1.7): 16 entries with a 4-byte grain. Fetches in U-mode, and
 *   loads and stores at data_priv() below M, are checked; so is every access
 *   that matches a locked entry. pmpcfg4-15 and pmpaddr16-63 read 0 and
 *   ignore writes (course).
 */
#include "cpu.h"

/* The Part 21 state as the machine starts. */
void user_reset(Cpu *c)
{
    c->priv = PRIV_M; /* a hart starts in M-mode (2.1.4) */
    if (c->has_user)
        c->mstatus |= MSTATUS_MPP; /* MPP reads M at reset (course) */
    for (int i = 0; i < PMP_ENTRIES; i++) {
        c->pmpcfg[i] = 0; /* A and L are 0 at reset (2.1.4); the course zeroes the rest too */
        c->pmpaddr[i] = 0;
    }
}

/* ---------------------------------------------------------------- user */

/*
 * The level whose permissions a load or store uses.
 *
 * TODO user: while mstatus.MPRV is set, the level in MPP (bits 12:11);
 * otherwise c->priv (2.1.1.6.4). Fetches always use c->priv.
 */
uint32_t data_priv(const Cpu *c)
{
    return c->priv;
}

/*
 * May the hart, at its level now, use CSR number csr?
 *
 * TODO user: yes when bits 9:8 of the number are at most c->priv.
 */
int csr_allowed(const Cpu *c, uint32_t csr)
{
    (void)c;
    (void)csr;
    return 1;
}

/*
 * The CSRs Part 21 adds or changes. Returns 1 and sets *v for one of them,
 * else 0 (then Part 19's csr_read answers).
 *
 * TODO user:
 * - On every machine, -u or not: mvendorid, marchid, mimpid, mconfigptr
 *   and mstatush read 0.
 * - Only with -u (c->has_user):
 *     mstatus      the stored MIE, MPIE, MPP, MPRV and TW
 *     misa         MISA_RV32IMU
 *     mcounteren, menvcfg, menvcfgh   0
 *     pmpcfg0-3    pmp_read_cfg(c, N); pmpcfg4-15 read 0
 *     pmpaddr0-15  c->pmpaddr[N]; pmpaddr16-63 read 0
 */
int user_csr_read(const Cpu *c, uint32_t csr, uint32_t *v)
{
    (void)c;
    (void)csr;
    (void)v;
    return 0;
}

/*
 * Write a CSR Part 21 adds or changes. Returns 1 if it was one, else 0
 * (then Part 19's csr_write does it).
 *
 * TODO user:
 * - On every machine: a write to mstatush does nothing.
 * - Only with -u:
 *     mstatus      keep MIE, MPIE, MPRV and TW. MPP takes U (0) or M (3);
 *                  for 1 or 2 it keeps its old value.
 *     mcounteren, menvcfg, menvcfgh   nothing (they stay 0)
 *     pmpcfg0-3    pmp_write_cfg(c, N, v); pmpcfg4-15 nothing
 *     pmpaddr0-15  pmp_write_addr(c, N, v); pmpaddr16-63 nothing
 */
int user_csr_write(Cpu *c, uint32_t csr, uint32_t v)
{
    (void)c;
    (void)csr;
    (void)v;
    return 0;
}

/*
 * A trap, after Part 19's MIE and MPIE.
 *
 * TODO user: with -u, MPP = the level the trap came from (c->priv), and
 * the hart goes to M-mode.
 */
void user_trap(Cpu *c)
{
    (void)c;
}

/*
 * mret, after Part 19's MIE and MPIE.
 *
 * TODO user: with -u, the hart goes to the level in MPP, MPP becomes U,
 * and MPRV becomes 0 unless the new level is M.
 */
void user_mret(Cpu *c)
{
    (void)c;
}

/* ---------------------------------------------------------------- pmp */

/* pmpcfgN (N = 0 to 3): the config bytes of entries 4N to 4N + 3, entry 4N in bits 7:0. */
uint32_t pmp_read_cfg(const Cpu *c, uint32_t n)
{
    uint32_t v = 0;
    for (uint32_t k = 0; k < 4; k++)
        v |= (uint32_t)c->pmpcfg[n * 4 + k] << (8 * k);
    return v;
}

/*
 * Write pmpcfgN: four config bytes, entry 4N's in bits 7:0.
 *
 * TODO pmp: a locked byte (PMP_L) keeps its value (2.1.7.1.2). The others
 * read 0 in bits 6:5, and a byte with W but not R gets R = W = 0 (course,
 * as QEMU does: the spec reserves that combination).
 */
void pmp_write_cfg(Cpu *c, uint32_t n, uint32_t v)
{
    for (uint32_t k = 0; k < 4; k++)
        c->pmpcfg[n * 4 + k] = (uint8_t)(v >> (8 * k));
}

/*
 * Write pmpaddrI.
 *
 * TODO pmp: nothing happens if entry I is locked, or if entry I + 1 is a
 * locked TOR entry, whose bottom pmpaddrI is (2.1.7.1.2).
 */
void pmp_write_addr(Cpu *c, uint32_t i, uint32_t v)
{
    c->pmpaddr[i] = v;
}

/*
 * May an access of size bytes at addr, of this kind, at level priv,
 * happen? Returns 1 or 0.
 *
 * TODO pmp (2.1.7.1): each entry's mode A is (c->pmpcfg[i] >> PMP_A_SHIFT)
 * & 3. Its bytes, as 64-bit numbers (pmpaddr holds address bits 33:2):
 *   OFF    none
 *   TOR    from pmpaddr[i-1] * 4 (0 for entry 0) up to pmpaddr[i] * 4,
 *          not including it; none if the bottom is not below the top
 *   NA4    the 4 bytes at pmpaddr[i] * 4
 *   NAPOT  k trailing ones in pmpaddr[i] mean 2^(k+3) bytes, at
 *          pmpaddr[i] * 4 with its low k + 3 bits cleared (Table 14);
 *          all ones covers everything
 * Then go through the entries from 0 up. The first that matches any byte
 * decides: if it does not cover them all, the access fails. M-mode passes
 * if that entry is not locked; otherwise its R (load), W (store) or X
 * (fetch) bit decides. If no entry matches, only M-mode may.
 */
int pmp_check(const Cpu *c, uint32_t addr, uint32_t size, enum access kind, uint32_t priv)
{
    (void)c;
    (void)addr;
    (void)size;
    (void)kind;
    (void)priv;
    return 1;
}
