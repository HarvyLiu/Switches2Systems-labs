/*
 * disasm.c: print one instruction word as assembly, the way the course's
 * disassembler does: x numbers (x5, not t0), immediates in decimal, and
 * branch and jump targets as absolute hex addresses (0x10014).
 */
#include <stdio.h>

#include "decode.h"

/* fence's two sets of 4 bits, written as letters: 0b1111 is "iorw". */
static const char *fence_set(uint32_t bits, char buf[5])
{
    int n = 0;
    if (bits & 8) buf[n++] = 'i';
    if (bits & 4) buf[n++] = 'o';
    if (bits & 2) buf[n++] = 'r';
    if (bits & 1) buf[n++] = 'w';
    if (n == 0) buf[n++] = '0';
    buf[n] = '\0';
    return buf;
}

void disassemble(uint32_t w, uint32_t pc, char *out, size_t size)
{
    enum op op = identify(w);
    const char *name = op_name(op);
    char pred[5], succ[5];
    (void)pc; /* delete this when jal and the branches use pc */

    switch (op) {
    case OP_UNKNOWN:
        snprintf(out, size, "unknown");
        break;

    /* A worked example. U-type: the upper 20 bits, as they appear in the
       word: lui x1, 0x12345 */
    case OP_LUI: case OP_AUIPC:
        snprintf(out, size, "%s x%u, 0x%x", name, rd(w), imm_u(w) >> 12);
        break;

    /*
     * TODO decode: the other formats. The course's disassembler prints
     *   jal x1, 0x100d4            J-type: the target is pc + the offset, in hex
     *   beq x0, x0, 0x100a4        B-type: rs1, rs2, then pc + the offset
     *   jalr x0, 0(x1)             jalr and the loads: rd, offset(rs1)
     *   lw x7, 0(x31)
     *   sw x8, 0(x31)              stores: rs2, offset(rs1)
     *   addi x4, x0, -1            I-type: the immediate in decimal, signed
     *   slli x10, x8, 4            shifts: the amount (the rs2 field)
     *   add x13, x8, x8            R-type, and the M extension: rd, rs1, rs2
     * Print a signed immediate with %d and as_signed(...).
     */

    /* fence: which earlier accesses must finish before which later ones */
    case OP_FENCE:
        if ((w >> 28) == 8 && ((w >> 20) & 0xff) == 0x33)
            snprintf(out, size, "fence.tso");
        else
            snprintf(out, size, "fence %s, %s", fence_set((w >> 24) & 0xf, pred),
                     fence_set((w >> 20) & 0xf, succ));
        break;

    case OP_ECALL: case OP_EBREAK:
        snprintf(out, size, "%s", name);
        break;

    default: /* delete this when every instruction has its case */
        snprintf(out, size, "%s (not written yet)", name);
        break;
    }
}
