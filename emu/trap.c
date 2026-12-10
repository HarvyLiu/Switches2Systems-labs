/*
 * trap.c: Part 19 (trap-project), the CSRs, traps, interrupts and the
 * timer, as the course's browser simulator has them. The facts are from the
 * RISC-V Privileged spec (machine mode); the choices marked "course" are
 * this machine's own.
 *
 * The first step: add trap.c to SRCS in the Makefile. Then make test runs
 * three more checkpoints after check-exit, each with its own TODOs here:
 *   make check-csr     TODO csr:   the six CSR instructions
 *   make check-traps   TODO traps: traps, ecall, ebreak and mret
 *   make check-timer   TODO timer: the timer, its interrupt and wfi
 * cpu.h has the CSR numbers, the bits and the causes. The calls into this
 * file from exec.c, mem.c, load.c and main.c are yours to add; the chapter
 * shows where each one goes.
 *
 * The rules this file keeps:
 * - Traps happen only while mtvec != 0 (course). With mtvec = 0 there is no
 *   handler, so a fault stops the machine as it did in Part 16, and ecall
 *   and ebreak stop it too.
 * - A trap: mepc = the instruction's address, mcause = the cause, mtval =
 *   the bad address or instruction word (0 for ecall and ebreak), MPIE =
 *   MIE, MIE = 0, and the PC goes to mtvec. The instruction does not run.
 * - Time (course): every step is one tick of mcycle and mtime, an
 *   instruction or a trap entry. minstret counts only instructions that
 *   retire. An instruction reads a counter as it was before its own tick;
 *   after a write, the next instruction reads exactly the written value.
 */
#include <stdarg.h>
#include <stdio.h>

#include "cpu.h"
#include "decode.h"

#define MRET_WORD 0x30200073u
#define WFI_WORD  0x10500073u

/* Every CSR 0, as the machine starts. mtimecmp starts as all ones (course),
   so no timer interrupt is pending until a program sets it. */
void csr_reset(Cpu *c)
{
    c->mstatus = c->mie = c->mtvec = c->mscratch = 0;
    c->mepc = c->mcause = c->mtval = 0;
    c->mcycle = c->minstret = c->mtime = 0;
    c->mtimecmp = ~0ull;
}

/*
 * mip: the interrupts that are pending.
 *
 * TODO timer: only the timer can be pending here. Return MIP_MTIP while
 * mtime >= mtimecmp (both 64-bit, unsigned), else 0.
 */
static uint32_t mip(const Cpu *c)
{
    (void)c;
    return 0;
}

/* ---------------------------------------------------------------- csr */

/* Read CSR number csr into *v. Returns 0 if this machine has no such CSR. */
static int csr_read(const Cpu *c, uint32_t csr, uint32_t *v)
{
    switch (csr) {
    /* The counters: 64 bits each, so two CSRs each. They count once tick() is written. */
    case CSR_MCYCLE:    *v = (uint32_t)c->mcycle; return 1;
    case CSR_MCYCLEH:   *v = (uint32_t)(c->mcycle >> 32); return 1;
    case CSR_MINSTRET:  *v = (uint32_t)c->minstret; return 1;
    case CSR_MINSTRETH: *v = (uint32_t)(c->minstret >> 32); return 1;
    /*
     * TODO csr: the others this machine has, from the Cpu struct:
     *   mstatus   the stored MIE and MPIE bits, with MSTATUS_MPP always set
     *   misa      always MISA_RV32IM
     *   mie, mtvec, mscratch, mepc, mcause, mtval   as stored
     *   mip       mip(c)
     *   mhartid   always 0
     */
    }
    return 0;
}

/*
 * Write one half of a 64-bit counter so that the next step reads v there.
 * This step's own tick still comes (tick(), at the end of the step), so we
 * store one less than what the next step must read.
 */
static void write_counter(uint64_t *ctr, int high, uint32_t v)
{
    uint64_t next = *ctr + 1; /* what the next step would read */
    if (high)
        next = ((uint64_t)v << 32) | (next & 0xffffffffull);
    else
        next = (next & 0xffffffff00000000ull) | v;
    *ctr = next - 1;
}

/* Write a CSR this machine has (not a read-only one). */
static void csr_write(Cpu *c, uint32_t csr, uint32_t v)
{
    switch (csr) {
    case CSR_MCYCLE:    write_counter(&c->mcycle, 0, v); break;
    case CSR_MCYCLEH:   write_counter(&c->mcycle, 1, v); break;
    case CSR_MINSTRET:  write_counter(&c->minstret, 0, v); break;
    case CSR_MINSTRETH: write_counter(&c->minstret, 1, v); break;
    /*
     * TODO csr: each CSR keeps only the bits it has:
     *   mstatus   only MSTATUS_MIE and MSTATUS_MPIE
     *   mie       only MIP_MSIP, MIP_MTIP and MIP_MEIP
     *   mtvec     bits 1:0 cleared (Direct mode is the only mode)
     *   mepc      bits 1:0 cleared
     *   mscratch, mcause, mtval   all 32 bits
     * misa cannot change and mip's bits are read-only: a write to them
     * does nothing.
     */
    default: break;
    }
}

/* ---------------------------------------------------------------- traps */

/*
 * Take a trap: save where and why, turn interrupts off, and go to the
 * handler at mtvec. Returns 1, or 0 if the machine stopped instead.
 *
 * TODO traps:
 * - If mtvec is not an address in the program (TEXT_BASE up to
 *   c->text_end), stop with a FAULT instead: c->message already says why
 *   the trap happened.
 * - mepc = the PC (bits 1:0 cleared), mcause, mtval = tval.
 * - mstatus: MPIE = the old MIE, then MIE = 0.
 * - The PC goes to mtvec.
 * - A trap entry is a step of its own: c->steps++, and tick(c, 0) (a tick
 *   that does not retire).
 * Until then, a trap stops the machine.
 */
static int enter_trap(Cpu *c, uint32_t mcause, uint32_t tval)
{
    (void)mcause;
    (void)tval;
    c->status = FAULT;
    return 0;
}

/*
 * An exception: the instruction at the PC cannot run. With no handler
 * (mtvec = 0), stop as in Part 16: a fault, or for ecall and ebreak a halt.
 * With one, trap. The message is the reason in words. Returns 0 (the
 * instruction did not run), so a caller can write return exception(...).
 */
int exception(Cpu *c, uint32_t cause, uint32_t tval, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(c->message, sizeof c->message, format, args);
    va_end(args);
    if (c->mtvec == 0) {
        c->status = (cause == CAUSE_ECALL_M || cause == CAUSE_BREAKPOINT) ? HALTED : FAULT;
        return 0;
    }
    enter_trap(c, cause, tval);
    return 0;
}

/*
 * Called at the start of every step, before the fetch. Returns 1 if it took
 * an interrupt (that is the whole step), else 0.
 *
 * TODO timer: an interrupt is taken when mstatus.MIE is 1 and an interrupt
 * is both enabled and pending (mie & mip(c) != 0). With mtvec = 0, stop with
 * a FAULT instead. Otherwise trap with mcause = CAUSE_INTERRUPT |
 * INTERRUPT_TIMER and mtval = 0; mepc is the instruction that has not run
 * yet.
 */
int take_interrupt(Cpu *c)
{
    (void)c;
    return 0;
}

/*
 * One step has passed (an instruction, or a trap entry).
 *
 * TODO timer: mcycle and mtime go up by one, and minstret too if an
 * instruction retired.
 */
void tick(Cpu *c, int retired)
{
    (void)c;
    (void)retired;
}

/* ---------------------------------------------------------------- instructions */

static const char *const CSR_OP[8] = { "", "csrrw", "csrrs", "csrrc", "", "csrrwi", "csrrsi", "csrrci" };

/*
 * The SYSTEM instructions that identify() does not know: the six CSR
 * instructions, mret and wfi. Anything else is an illegal instruction.
 * Returns 1 if the instruction ran: then *value is for rd, and *next is the
 * next PC (it stays pc + 4 but for mret). Returns 0 if it did not run (an
 * exception).
 */
int system_op(Cpu *c, uint32_t w, uint32_t *value, uint32_t *next)
{
    uint32_t pc = c->pc;
    if (w == MRET_WORD) {
        /*
         * TODO traps: mret. mstatus: MIE = MPIE, then MPIE = 1. The next PC
         * is mepc. rd is x0, so *value = 0. Then return 1.
         */
    }
    if (w == WFI_WORD) {
        /*
         * TODO timer: wfi (course). If an enabled interrupt is already
         * pending, it does nothing. Otherwise, if the timer interrupt is
         * enabled (mie has MIP_MTIP), mtime jumps forward so that the next
         * step reads mtime = mtimecmp. Otherwise it does nothing: no key
         * ever comes here. *value = 0; return 1.
         */
    }
    uint32_t f3 = funct3(w);
    if (opcode(w) == 0x73 && f3 != 0 && f3 != 4) {
        uint32_t csr = w >> 20;
        uint32_t field = rs1(w); /* rs1, or the 5-bit number in the i forms */
        uint32_t src = 0;        /* what to write, set or clear */
        int writes = 0;          /* does this instruction write the CSR? */
        uint32_t old;
        if (!csr_read(c, csr, &old))
            return exception(c, CAUSE_ILLEGAL, w, "%s at 0x%08x uses CSR 0x%03x, which this machine does not have.",
                             CSR_OP[f3], pc, csr);
        /*
         * TODO csr:
         * - src is the value in rs1 for csrrw, csrrs and csrrc (funct3 1 to
         *   3), and the 5-bit number field itself for the i forms (5 to 7).
         * - csrrw and csrrwi always write. The others write only when field
         *   is not 0: csrrs and csrrc with x0, or the i forms with 0, only
         *   read.
         * - A write to a read-only CSR (the top two bits of its number are
         *   11) is an illegal instruction, with mtval = the word.
         */
        (void)field;
        if (writes)
            csr_write(c, csr, f3 % 4 == 1 ? src : f3 % 4 == 2 ? old | src : old & ~src);
        *value = old;
        return 1;
    }
    (void)next;
    return exception(c, CAUSE_ILLEGAL, w, "0x%08x at 0x%08x is not an RV32IM instruction.", w, pc);
}

/* ---------------------------------------------------------------- the timer */

/* Is addr one of the four timer registers? */
int is_timer(uint32_t addr)
{
    return addr >= MTIME_LO && addr - MTIME_LO < 16;
}

/*
 * TODO timer: the four registers take whole words only; a byte or halfword
 * access is an access fault (CAUSE_LOAD_ACCESS here, CAUSE_STORE_ACCESS in
 * timer_store), with mtval = addr. MTIME_LO and MTIME_HI are the low and
 * high words of mtime, MTIMECMP_LO and MTIMECMP_HI those of mtimecmp. A
 * store to mtime must give the next step the stored word: write_counter
 * does that. Return 1 when the access worked.
 */
int timer_load(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t *value)
{
    (void)size;
    (void)value;
    return exception(c, CAUSE_LOAD_ACCESS, addr, "%s from 0x%08x: the timer is not written yet (trap.c).", name, addr);
}

int timer_store(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t value)
{
    (void)size;
    (void)value;
    return exception(c, CAUSE_STORE_ACCESS, addr, "%s to 0x%08x: the timer is not written yet (trap.c).", name, addr);
}

/* ---------------------------------------------------------------- the dump */

/* The CSR lines of the register dump, after x31 (the trap images' .dump files have them). */
void print_csrs(const Cpu *c)
{
    uint32_t mstatus = 0;
    csr_read(c, CSR_MSTATUS, &mstatus);
    printf("mstatus = 0x%08x\n", mstatus);
    printf("mie = 0x%08x\n", c->mie);
    printf("mip = 0x%08x\n", mip(c));
    printf("mtvec = 0x%08x\n", c->mtvec);
    printf("mscratch = 0x%08x\n", c->mscratch);
    printf("mepc = 0x%08x\n", c->mepc);
    printf("mcause = 0x%08x\n", c->mcause);
    printf("mtval = 0x%08x\n", c->mtval);
}
