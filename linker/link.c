/*
 * link.c: checkpoints B, C and D (relocation). minild.c calls these while
 * it links; minild.h says what each one gets and returns.
 */
#include "minild.h"

/*
 * TODO (B): define(). minild.c calls it once for every global or weak
 * symbol that a file defines, file by file in command-line order, after
 * the names link.ld sets. Keep one entry per name in the global table
 * (find_global, add_global) and decide which definition counts, with the
 * chapter's rule for strong and weak symbols. When two strong definitions
 * clash, call multiple_definition(name, file, the file that defined it
 * first). make test-resolve compares your link map (./minild -m) with
 * GNU ld's, and your error messages with ld's.
 */
void define(const char *name, uint32_t addr, int weak, const char *file)
{
    (void)name;
    (void)addr;
    (void)weak;
    (void)file;
}

/*
 * TODO (C): the field writers. Each returns insn with its immediate field
 * replaced by the right bits of value, and every other bit unchanged:
 *   u_type  bits 31:12 = %hi(value), the upper 20 bits after the +1 rule
 *   i_type  bits 31:20 = value[11:0]
 *   s_type  bits 31:25 = value[11:5], bits 11:7 = value[4:0]
 *   b_type  value is an even offset: imm[12|10:5] in 31:25, imm[4:1|11] in 11:7
 *   j_type  value is an even offset: imm[20|10:1|11|19:12] in 31:12
 * make test-fields tries them on instruction words taken from real links.
 */
uint32_t u_type(uint32_t insn, uint32_t value)
{
    (void)value;
    return insn;
}

uint32_t i_type(uint32_t insn, uint32_t value)
{
    (void)value;
    return insn;
}

uint32_t s_type(uint32_t insn, uint32_t value)
{
    (void)value;
    return insn;
}

uint32_t b_type(uint32_t insn, uint32_t value)
{
    (void)value;
    return insn;
}

uint32_t j_type(uint32_t insn, uint32_t value)
{
    (void)value;
    return insn;
}

/*
 * TODO (D): relocate(), one relocation entry. Handle R_RISCV_32,
 * R_RISCV_HI20, R_RISCV_LO12_I, R_RISCV_LO12_S, R_RISCV_BRANCH, R_RISCV_JAL
 * and R_RISCV_CALL_PLT (with R_RISCV_CALL, its old name): compute the value
 * from S, A and P as the psABI says for the type, and write it into the
 * word (or, for a call, the two words) at where with read32, write32 and
 * your field writers. Return -1 for any other type. minild.c applies the
 * PC-relative pairs (R_RISCV_PCREL_HI20 and _LO12) itself, with your
 * u_type, i_type and s_type, and skips R_RISCV_RELAX.
 * make test-relocs compares every word you patch with GNU ld's.
 */
int relocate(unsigned type, uint32_t P, uint32_t S, uint32_t A, uint8_t *where)
{
    (void)type;
    (void)P;
    (void)S;
    (void)A;
    (void)where;
    return -1;
}
