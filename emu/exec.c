/*
 * exec.c: run instructions, one step at a time.
 *
 * Every register value is a uint32_t, and all the arithmetic is done on
 * uint32_t. Unsigned arithmetic in C wraps around modulo 2^32, exactly as
 * the hardware does. Signed overflow would be undefined behavior in C, so
 * we never compute on int32_t where a result could overflow.
 */
#include <stdarg.h>
#include <stdio.h>

#include "cpu.h"
#include "decode.h"

/* Stop the machine and say why. The format works like printf's. */
void stop(Cpu *c, enum status why, const char *format, ...)
{
    va_list args;
    c->status = why;
    va_start(args, format);
    vsnprintf(c->message, sizeof c->message, format, args);
    va_end(args);
}

/* Run one instruction. */
void step(Cpu *c)
{
    uint32_t w;
    if (c->status != RUNNING || !fetch(c, &w))
        return;

    enum op op = identify(w);
    uint32_t pc = c->pc;
    uint32_t a = c->x[rs1(w)]; /* the value in rs1 */
    uint32_t b = c->x[rs2(w)]; /* the value in rs2 */
    uint32_t next = pc + 4;    /* the next-PC rule: PC + 4 unless a branch or jump says otherwise */
    uint32_t v = 0;            /* the result, for rd */
    int writes_rd = 1;         /* does this instruction write rd? */

    switch (op) {
    /* ---- arithmetic, logic and shifts (emu-alu) ---- */
    /* Two worked examples: */
    case OP_ADDI: v = a + imm_i(w); break;
    case OP_ADD:  v = a + b; break;
    /*
     * TODO alu: lui, auipc, slti, sltiu, xori, ori, andi, slli, srli, srai,
     * sub, sll, slt, sltu, xor, srl, sra, or, and.
     *   - Compute on uint32_t, so wraparound is defined.
     *   - slt, slti and the signed branches compare as_signed(...) values.
     *   - A shift uses only the low 5 bits of the amount: b & 31.
     *   - sra and srai copy the sign bit in from the left. >> on a uint32_t
     *     brings in zeros, so put the ones in yourself.
     */

    /* ---- branches and jumps (emu-control) ---- */
    /*
     * TODO control: jal, jalr, beq, bne, blt, bge, bltu, bgeu.
     *   - jal and jalr write the return address, pc + 4, to rd.
     *   - jalr jumps to (rs1 + imm_i) with bit 0 cleared.
     *   - A branch writes no register (writes_rd = 0). If it is taken,
     *     next = pc + imm_b(w).
     */

    /* ---- loads and stores (emu-memory) ---- */
    /*
     * TODO memory: lb, lh, lw, lbu, lhu, sb, sh, sw.
     *   - The address is rs1 + the immediate (imm_i for loads, imm_s for
     *     stores).
     *   - Use mem_load and mem_store (mem.c), with the instruction's name.
     *     If they return 0 there was a fault: return at once, so the
     *     instruction does not finish.
     *   - lb and lh sign-extend the value they load; lbu and lhu do not.
     *   - Stores write no register.
     *
     * TODO memory: the M extension, mul, mulh, mulhsu, mulhu, div, divu,
     * rem, remu.
     *   - mul: the low 32 bits of the product.
     *   - mulh, mulhsu, mulhu: the high 32 bits of the 64-bit product. Use
     *     int64_t and uint64_t; shift a uint64_t, not a negative int64_t.
     *   - Division by zero: the quotient has all bits set, and the
     *     remainder is the dividend.
     *   - div of 0x80000000 (INT_MIN) by -1: the quotient is INT_MIN and
     *     the remainder 0. In C that division is undefined behavior, so
     *     check for it before you divide.
     */

    /* ---- the rest ---- */
    case OP_FENCE:
        writes_rd = 0; /* one CPU, no caches: there is nothing to put in order */
        break;
    case OP_ECALL:
        stop(c, HALTED, "ecall at 0x%08x asks an operating system for a service. There is none here: traps come in Part 19.", pc);
        return;
    case OP_EBREAK:
        stop(c, HALTED, "ebreak at 0x%08x hands control to a debugger. There is none here: traps come in Part 19.", pc);
        return;
    case OP_UNKNOWN:
        stop(c, FAULT, "0x%08x at 0x%08x is not an RV32IM instruction.", w, pc);
        return;
    default: /* delete this when every instruction has its case */
        stop(c, FAULT, "%s at 0x%08x is not written yet in exec.c.", op_name(op), pc);
        return;
    }

    /* The instruction ran: write rd and move the PC on. */
    /* TODO alu: x0 always reads 0, so a write to it must be ignored. */
    if (writes_rd)
        c->x[rd(w)] = v;
    c->pc = next;
    c->steps++;

    /* The stop rule (Part 6): the program has finished when the PC reaches
       the end of the text. */
    if (c->status == RUNNING && c->pc == c->text_end)
        stop(c, DONE, "The program finished: the PC reached the end of the program.");
}

/* Run until the program stops, or until max_steps instructions have run. */
void run(Cpu *c, unsigned long max_steps)
{
    while (c->status == RUNNING) {
        if (c->steps >= max_steps) {
            stop(c, LIMIT, "still running after %lu steps, so it was stopped. Is there a loop that never ends? (-n sets the limit)",
                 max_steps);
            return;
        }
        step(c);
    }
}
