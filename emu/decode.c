/*
 * decode.c: take an instruction word apart with shifts and masks.
 *
 * Everything here works on uint32_t. Shifting an unsigned number right
 * always brings in zeros. Shifting a negative signed number right is
 * implementation-defined in C, so we never do it: sign extension is done
 * by hand instead (sign_extend below).
 *
 * The lines "(void)w;" only tell the compiler that w is not used yet, so
 * it does not warn. Delete each one when you write that function.
 */
#include "decode.h"

/* A worked example: the opcode is the lowest 7 bits, so mask them. */
uint32_t opcode(uint32_t w) { return w & 0x7f; }

/* TODO decode: shift each field down to bit 0, then mask it. */
uint32_t rd(uint32_t w) { (void)w; return 0; }     /* bits 11..7 */
uint32_t funct3(uint32_t w) { (void)w; return 0; } /* bits 14..12 */
uint32_t rs1(uint32_t w) { (void)w; return 0; }    /* bits 19..15 */
uint32_t rs2(uint32_t w) { (void)w; return 0; }    /* bits 24..20 */
uint32_t funct7(uint32_t w) { (void)w; return 0; } /* bits 31..25 */

/*
 * TODO decode: v holds a two's complement number that is `bits` bits wide.
 * If its top bit (the sign bit) is 1, set every bit above it to 1 too.
 * For example sign_extend(0xfff, 12) is 0xffffffff, and
 * sign_extend(0x7ff, 12) stays 0x000007ff.
 */
static uint32_t sign_extend(uint32_t v, int bits)
{
    (void)bits;
    return v;
}

/*
 * TODO decode: put each immediate together from its pieces, then
 * sign_extend it. The pieces of each format are in the Part 9 chapters
 * (encoding-ris and encoding-buj). imm_b and imm_j have no bit 0: it is
 * always 0.
 */
uint32_t imm_i(uint32_t w) /* imm[11:0] is bits 31..20 */
{
    (void)w;
    return sign_extend(0, 12); /* replace 0 with the pieces of w */
}

uint32_t imm_s(uint32_t w) /* imm[11:5] is bits 31..25, imm[4:0] is bits 11..7 */
{
    (void)w;
    return sign_extend(0, 12);
}

uint32_t imm_b(uint32_t w) /* imm[12|10:5] is bits 31..25, imm[4:1|11] is bits 11..7 */
{
    (void)w;
    return sign_extend(0, 13);
}

uint32_t imm_u(uint32_t w) /* imm[31:12] is bits 31..12, already in place */
{
    (void)w;
    return 0;
}

uint32_t imm_j(uint32_t w) /* imm[20|10:1|11|19:12] is bits 31..12 */
{
    (void)w;
    return sign_extend(0, 21);
}

/*
 * Converting a uint32_t above 0x7fffffff to int32_t is implementation-
 * defined in C (it is not undefined). GCC documents what it does: the
 * value is reduced modulo 2^32, so 0xffffffff becomes -1. That is exactly
 * two's complement, which is what we want.
 */
int32_t as_signed(uint32_t v)
{
    return (int32_t)v;
}

/*
 * Which instruction is w? First the opcode, then funct3, and for some
 * opcodes funct7. Be strict, as the course's disassembler is: a word whose
 * fields match no RV32IM instruction is OP_UNKNOWN. For example jalr needs
 * funct3 0, slli needs funct7 0, and ecall is exactly 0x00000073.
 */
enum op identify(uint32_t w)
{
    switch (opcode(w)) {
    /* Worked examples: these three opcodes are one instruction each. */
    case 0x37: return OP_LUI;
    case 0x17: return OP_AUIPC;
    case 0x6f: return OP_JAL;

    /*
     * TODO decode: the other opcodes.
     *   0x67 jalr       0x63 branches      0x03 loads       0x23 stores
     *   0x13 arithmetic with an immediate (funct7 tells srli from srai)
     *   0x33 arithmetic on two registers (funct7: 0x00 base, 0x20 sub
     *        and sra, 0x01 the M extension: mul ... remu)
     *   0x0f fence (funct3 0)
     *   0x73 ecall (the word 0x00000073) and ebreak (0x00100073)
     */
    }
    return OP_UNKNOWN;
}

static const char *const NAMES[OP_COUNT] = {
    [OP_UNKNOWN] = "unknown",
    [OP_LUI] = "lui", [OP_AUIPC] = "auipc", [OP_JAL] = "jal", [OP_JALR] = "jalr",
    [OP_BEQ] = "beq", [OP_BNE] = "bne", [OP_BLT] = "blt", [OP_BGE] = "bge",
    [OP_BLTU] = "bltu", [OP_BGEU] = "bgeu",
    [OP_LB] = "lb", [OP_LH] = "lh", [OP_LW] = "lw", [OP_LBU] = "lbu", [OP_LHU] = "lhu",
    [OP_SB] = "sb", [OP_SH] = "sh", [OP_SW] = "sw",
    [OP_ADDI] = "addi", [OP_SLTI] = "slti", [OP_SLTIU] = "sltiu", [OP_XORI] = "xori",
    [OP_ORI] = "ori", [OP_ANDI] = "andi",
    [OP_SLLI] = "slli", [OP_SRLI] = "srli", [OP_SRAI] = "srai",
    [OP_ADD] = "add", [OP_SUB] = "sub", [OP_SLL] = "sll", [OP_SLT] = "slt",
    [OP_SLTU] = "sltu", [OP_XOR] = "xor", [OP_SRL] = "srl", [OP_SRA] = "sra",
    [OP_OR] = "or", [OP_AND] = "and",
    [OP_FENCE] = "fence", [OP_ECALL] = "ecall", [OP_EBREAK] = "ebreak",
    [OP_MUL] = "mul", [OP_MULH] = "mulh", [OP_MULHSU] = "mulhsu", [OP_MULHU] = "mulhu",
    [OP_DIV] = "div", [OP_DIVU] = "divu", [OP_REM] = "rem", [OP_REMU] = "remu",
};

const char *op_name(enum op op)
{
    return op < OP_COUNT ? NAMES[op] : "unknown";
}
