/*
 * decode.h: taking an instruction word apart (decode.c) and printing it as
 * assembly (disasm.c).
 */
#ifndef DECODE_H
#define DECODE_H

#include <stddef.h>
#include <stdint.h>

/* The fields of an instruction word (Part 9). Each returns one field. */
uint32_t opcode(uint32_t w); /* bits 6..0 */
uint32_t rd(uint32_t w);     /* bits 11..7 */
uint32_t funct3(uint32_t w); /* bits 14..12 */
uint32_t rs1(uint32_t w);    /* bits 19..15 */
uint32_t rs2(uint32_t w);    /* bits 24..20, also the shift amount of slli, srli, srai */
uint32_t funct7(uint32_t w); /* bits 31..25 */

/*
 * The immediates, put together from their pieces and sign-extended to 32
 * bits. They are uint32_t bit patterns: 0xffffffff stands for -1.
 */
uint32_t imm_i(uint32_t w); /* I-type: addi, loads, jalr */
uint32_t imm_s(uint32_t w); /* S-type: stores */
uint32_t imm_b(uint32_t w); /* B-type: branches (always even) */
uint32_t imm_u(uint32_t w); /* U-type: lui, auipc (the low 12 bits are 0) */
uint32_t imm_j(uint32_t w); /* J-type: jal (always even) */

/* The same 32 bits read as a signed number (see decode.c). */
int32_t as_signed(uint32_t v);

/* Every RV32IM instruction, plus OP_UNKNOWN for a word that is none. */
enum op {
    OP_UNKNOWN,
    OP_LUI, OP_AUIPC, OP_JAL, OP_JALR,
    OP_BEQ, OP_BNE, OP_BLT, OP_BGE, OP_BLTU, OP_BGEU,
    OP_LB, OP_LH, OP_LW, OP_LBU, OP_LHU,
    OP_SB, OP_SH, OP_SW,
    OP_ADDI, OP_SLTI, OP_SLTIU, OP_XORI, OP_ORI, OP_ANDI,
    OP_SLLI, OP_SRLI, OP_SRAI,
    OP_ADD, OP_SUB, OP_SLL, OP_SLT, OP_SLTU, OP_XOR, OP_SRL, OP_SRA, OP_OR, OP_AND,
    OP_FENCE, OP_ECALL, OP_EBREAK,
    OP_MUL, OP_MULH, OP_MULHSU, OP_MULHU, OP_DIV, OP_DIVU, OP_REM, OP_REMU,
    OP_COUNT /* how many there are */
};

/* Which instruction a word is (OP_UNKNOWN if it is not one). */
enum op identify(uint32_t w);

/* The mnemonic: "addi" for OP_ADDI, "unknown" for OP_UNKNOWN. */
const char *op_name(enum op op);

/*
 * Write the assembly for word w, found at address pc, into out (which has
 * room for size bytes): "addi x5, x0, 10", with x numbers, and branch and
 * jump targets as absolute hex addresses.
 */
void disassemble(uint32_t w, uint32_t pc, char *out, size_t size);

#endif
