/*
 * encode.c (yours, 36.2, checkpoint 2): put the fields of each format
 * together with shifts and masks: Part 16's decode.c, run backwards.
 * README.md, "Checkpoint 2", has the bit layout of each format.
 *
 * Compute on uint32_t. Converting a negative int32_t to uint32_t is well
 * defined in C, but shifting a negative signed number left is undefined
 * behavior (UBSan stops the tests on it): convert first, then shift.
 */
#include "s2as.h"

/* TODO encode: funct7 | rs2 | rs1 | funct3 | rd | opcode */
uint32_t enc_r(uint32_t opcode, uint32_t rd, uint32_t f3, uint32_t rs1, uint32_t rs2, uint32_t f7)
{
    (void)opcode; (void)rd; (void)f3; (void)rs1; (void)rs2; (void)f7;
    todo("enc_r() in encode.c (36.2)");
    return 0;
}

/* TODO encode: imm[11:0] | rs1 | funct3 | rd | opcode */
uint32_t enc_i(uint32_t opcode, uint32_t rd, uint32_t f3, uint32_t rs1, int32_t imm)
{
    (void)opcode; (void)rd; (void)f3; (void)rs1; (void)imm;
    todo("enc_i() in encode.c (36.2)");
    return 0;
}

/* TODO encode: imm[11:5] | rs2 | rs1 | funct3 | imm[4:0] | opcode */
uint32_t enc_s(uint32_t opcode, uint32_t f3, uint32_t rs1, uint32_t rs2, int32_t imm)
{
    (void)opcode; (void)f3; (void)rs1; (void)rs2; (void)imm;
    todo("enc_s() in encode.c (36.2)");
    return 0;
}

/* TODO encode: imm[12] | imm[10:5] | rs2 | rs1 | funct3 | imm[4:1] | imm[11] | opcode */
uint32_t enc_b(uint32_t opcode, uint32_t f3, uint32_t rs1, uint32_t rs2, int32_t imm)
{
    (void)opcode; (void)f3; (void)rs1; (void)rs2; (void)imm;
    todo("enc_b() in encode.c (36.2)");
    return 0;
}

/* TODO encode: imm20 (the upper 20 bits) | rd | opcode */
uint32_t enc_u(uint32_t opcode, uint32_t rd, uint32_t imm20)
{
    (void)opcode; (void)rd; (void)imm20;
    todo("enc_u() in encode.c (36.2)");
    return 0;
}

/* TODO encode: imm[20] | imm[10:1] | imm[11] | imm[19:12] | rd | opcode */
uint32_t enc_j(uint32_t opcode, uint32_t rd, int32_t imm)
{
    (void)opcode; (void)rd; (void)imm;
    todo("enc_j() in encode.c (36.2)");
    return 0;
}
