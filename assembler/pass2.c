/*
 * pass2.c: pass 2, which turns each line into bytes. Every label has its
 * address after pass 1, so a branch, a jal or an la can be finished here:
 * s2as is also the linker for its one file.
 *
 * The first half is given: the instruction table, the operand helpers and
 * the driver that main.c calls for each line. The second half, from the
 * line "YOUR PART", is yours in 36.2 (README.md, "Checkpoints 3 to 5").
 */
#include <string.h>
#include "s2as.h"

/* ================================================================ given */

/* The base instructions: format, opcode, funct3, funct7. SH is an I-type
   shift (funct7 goes in imm[11:5]); SYS is a fixed word. */
enum fmt { R, I, SH, LD, ST, BR, U, JAL, JALR, SYS };
struct spec {
    const char *name;
    enum fmt fmt;
    uint32_t opcode, f3, f7;
};
static const struct spec SPECS[] = {
    {"lui", U, 0x37, 0, 0}, {"auipc", U, 0x17, 0, 0},
    {"jal", JAL, 0x6f, 0, 0}, {"jalr", JALR, 0x67, 0, 0},
    {"beq", BR, 0x63, 0, 0}, {"bne", BR, 0x63, 1, 0}, {"blt", BR, 0x63, 4, 0},
    {"bge", BR, 0x63, 5, 0}, {"bltu", BR, 0x63, 6, 0}, {"bgeu", BR, 0x63, 7, 0},
    {"lb", LD, 0x03, 0, 0}, {"lh", LD, 0x03, 1, 0}, {"lw", LD, 0x03, 2, 0},
    {"lbu", LD, 0x03, 4, 0}, {"lhu", LD, 0x03, 5, 0},
    {"sb", ST, 0x23, 0, 0}, {"sh", ST, 0x23, 1, 0}, {"sw", ST, 0x23, 2, 0},
    {"addi", I, 0x13, 0, 0}, {"slti", I, 0x13, 2, 0}, {"sltiu", I, 0x13, 3, 0},
    {"xori", I, 0x13, 4, 0}, {"ori", I, 0x13, 6, 0}, {"andi", I, 0x13, 7, 0},
    {"slli", SH, 0x13, 1, 0x00}, {"srli", SH, 0x13, 5, 0x00}, {"srai", SH, 0x13, 5, 0x20},
    {"add", R, 0x33, 0, 0x00}, {"sub", R, 0x33, 0, 0x20}, {"sll", R, 0x33, 1, 0x00},
    {"slt", R, 0x33, 2, 0x00}, {"sltu", R, 0x33, 3, 0x00}, {"xor", R, 0x33, 4, 0x00},
    {"srl", R, 0x33, 5, 0x00}, {"sra", R, 0x33, 5, 0x20}, {"or", R, 0x33, 6, 0x00},
    {"and", R, 0x33, 7, 0x00},
    {"mul", R, 0x33, 0, 0x01}, {"mulh", R, 0x33, 1, 0x01}, {"mulhsu", R, 0x33, 2, 0x01},
    {"mulhu", R, 0x33, 3, 0x01}, {"div", R, 0x33, 4, 0x01}, {"divu", R, 0x33, 5, 0x01},
    {"rem", R, 0x33, 6, 0x01}, {"remu", R, 0x33, 7, 0x01},
    {"fence", SYS, 0x0ff0000f, 0, 0}, {"ecall", SYS, 0x00000073, 0, 0},
    {"ebreak", SYS, 0x00100073, 0, 0},
};
#define NSPECS (int)(sizeof SPECS / sizeof SPECS[0])

uint32_t pc;
int cur_num;

const struct spec *find_spec(const char *name)
{
    for (int i = 0; i < NSPECS; i++)
        if (strcmp(SPECS[i].name, name) == 0)
            return &SPECS[i];
    return NULL;
}

void emit(uint32_t word)
{
    put_bytes(SEC_TEXT, pc, word, 4);
    pc += 4;
}

/* ------------------------------------------------------------ operands */

int split_operands(const struct line *ln, int first, struct opnd *ops)
{
    int n = 0, i = first + 1;
    if (i == ln->ntok)
        return 0;                                   /* ret, nop: no operands */
    for (;;) {
        int start = i;
        while (i < ln->ntok && ln->tok[i].kind != T_COMMA)
            i++;
        if (i == start) { error_at(ln->num, "an operand is missing"); return -1; }
        if (n == MAX_OPS) { error_at(ln->num, "too many operands"); return -1; }
        ops[n].tok = &ln->tok[start];
        ops[n].ntok = i - start;
        n++;
        if (i == ln->ntok)
            return n;
        i++;                                        /* the comma */
        if (i == ln->ntok) { error_at(ln->num, "an operand is missing after the last comma"); return -1; }
    }
}

int nops_is(int n, int want, const char *op, const char *usage)
{
    if (n == want)
        return 1;
    error_at(cur_num, "%s takes %d operand%s: %s %s", op, want, want == 1 ? "" : "s", op, usage);
    return 0;
}

int reg_op(const struct opnd *o)
{
    int r = o->ntok == 1 && o->tok[0].kind == T_NAME ? parse_reg(o->tok[0].text) : -1;
    if (r < 0) {
        error_at(cur_num, "'%s' is not a register (x0 to x31, or a name such as a0, t1 or sp)", o->tok[0].text);
        return 0;
    }
    return r;
}

int64_t num_op(const struct opnd *o, int64_t lo, int64_t hi, const char *what)
{
    if (o->ntok != 1 || o->tok[0].kind != T_NUM) {
        error_at(cur_num, "%s must be a number (got '%s')", what, o->tok[0].text);
        return 0;
    }
    int64_t v = o->tok[0].value;
    if (v < lo || v > hi) {
        error_at(cur_num, "%s must be between %lld and %lld (got %lld)", what, (long long)lo, (long long)hi, (long long)v);
        return 0;
    }
    return v;
}

void mem_op(const struct opnd *o, int32_t *off, int *base)
{
    const struct token *t = o->tok;
    *off = 0;
    *base = 0;
    if (o->ntok == 4 && t[0].kind == T_NUM && t[1].kind == T_LPAREN && t[3].kind == T_RPAREN) {
        struct opnd num = { t, 1 }, reg = { t + 2, 1 };
        *off = (int32_t)num_op(&num, -2048, 2047, "the offset");
        *base = reg_op(&reg);
    } else if (o->ntok == 3 && t[0].kind == T_LPAREN && t[2].kind == T_RPAREN) {
        struct opnd reg = { t + 1, 1 };
        *base = reg_op(&reg);
    } else {
        error_at(cur_num, "expected offset(register), such as 8(sp) (got '%s'...)", t[0].text);
    }
}

uint32_t label_op(const struct opnd *o)
{
    uint32_t addr;
    if (o->ntok == 1 && o->tok[0].kind == T_NAME && find_label(o->tok[0].text, &addr))
        return addr;
    error_at(cur_num, "expected a label (got '%s')", o->tok[0].text);
    return pc;
}

/* ------------------------------------------------------------ base instructions */

void base(const char *name, int rd, int rs1, int rs2, int32_t imm)
{
    const struct spec *s = find_spec(name);
    uint32_t d = (uint32_t)rd, a = (uint32_t)rs1, b = (uint32_t)rs2;
    switch (s->fmt) {
    case R:    emit(enc_r(s->opcode, d, s->f3, a, b, s->f7)); break;
    case I: case LD: case JALR:
               emit(enc_i(s->opcode, d, s->f3, a, imm)); break;
    case SH:   emit(enc_i(s->opcode, d, s->f3, a, (int32_t)(s->f7 << 5 | (uint32_t)imm))); break;
    case ST:   emit(enc_s(s->opcode, s->f3, a, b, imm)); break;
    case BR:   emit(enc_b(s->opcode, s->f3, a, b, imm)); break;
    case U:    emit(enc_u(s->opcode, d, (uint32_t)imm)); break;
    case JAL:  emit(enc_j(s->opcode, d, imm)); break;
    case SYS:  emit(s->opcode); break;
    }
}

/* A base instruction: check its operands, then emit it. Branches and
   jal use your branch_offset() for the distance to their label. */
void base_instruction(const struct spec *s, const struct opnd *o, int n)
{
    const char *op = s->name;
    int32_t off;
    int b;
    switch (s->fmt) {
    case R:
        if (nops_is(n, 3, op, "rd, rs1, rs2"))
            base(op, reg_op(&o[0]), reg_op(&o[1]), reg_op(&o[2]), 0);
        return;
    case I:
        if (nops_is(n, 3, op, "rd, rs1, imm"))
            base(op, reg_op(&o[0]), reg_op(&o[1]), 0, (int32_t)num_op(&o[2], -2048, 2047, "the immediate"));
        return;
    case SH:
        if (nops_is(n, 3, op, "rd, rs1, shamt"))
            base(op, reg_op(&o[0]), reg_op(&o[1]), 0, (int32_t)num_op(&o[2], 0, 31, "the shift amount"));
        return;
    case LD:
        if (nops_is(n, 2, op, "rd, offset(rs1)")) {
            int rd = reg_op(&o[0]);
            mem_op(&o[1], &off, &b);
            base(op, rd, b, 0, off);
        }
        return;
    case ST:
        if (nops_is(n, 2, op, "rs2, offset(rs1)")) {
            int rs2 = reg_op(&o[0]);
            mem_op(&o[1], &off, &b);
            base(op, 0, b, rs2, off);
        }
        return;
    case BR:
        if (nops_is(n, 3, op, "rs1, rs2, label")) {
            int rs1 = reg_op(&o[0]), rs2 = reg_op(&o[1]);
            base(op, 0, rs1, rs2, branch_offset(label_op(&o[2]), -4096, 4094, op));
        }
        return;
    case U:
        if (nops_is(n, 2, op, "rd, imm20"))
            base(op, reg_op(&o[0]), 0, 0, (int32_t)num_op(&o[1], 0, 0xfffff, "the immediate"));
        return;
    case JAL:                                       /* jal label is jal ra, label */
        if (n == 1)
            base(op, 1, 0, 0, branch_offset(label_op(&o[0]), -1048576, 1048574, op));
        else if (nops_is(n, 2, op, "rd, label")) {
            int rd = reg_op(&o[0]);
            base(op, rd, 0, 0, branch_offset(label_op(&o[1]), -1048576, 1048574, op));
        }
        return;
    case JALR:                                      /* jalr rs, jalr rd, off(rs), jalr rd, rs, imm */
        if (n == 1)
            base(op, 1, reg_op(&o[0]), 0, 0);
        else if (n == 2) {
            int rd = reg_op(&o[0]);
            mem_op(&o[1], &off, &b);
            base(op, rd, b, 0, off);
        } else if (nops_is(n, 3, op, "rd, offset(rs1)"))
            base(op, reg_op(&o[0]), reg_op(&o[1]), 0, (int32_t)num_op(&o[2], -2048, 2047, "the immediate"));
        return;
    case SYS:
        if (nops_is(n, 0, op, ""))
            base(op, 0, 0, 0, 0);
        return;
    }
}

/* ------------------------------------------------------------ the driver */

/*
 * Pass 2 for one line (main.c calls it for every line, in order). The
 * counters move exactly as in pass 1, because count_line does it again.
 * With write 0 (s2as -s) it stops after the label check.
 */
void pass2_line(const struct line *ln, int write)
{
    int sec = section;
    uint32_t addr = counter[sec];
    count_line(ln, 2);
    if (section != sec)
        return;                                     /* .text or .data: no bytes */
    uint32_t size = counter[sec] - addr;
    uint32_t base_addr = sec == SEC_TEXT ? TEXT_BASE : DATA_BASE;
    uint32_t max = sec == SEC_TEXT ? TEXT_MAX : DATA_MAX;
    if (addr - base_addr + size > max) {
        error_at(ln->num, "the %s section is full (at most %u bytes)", sec == SEC_TEXT ? ".text" : ".data", (unsigned)max);
        return;
    }
    if (check_labels(ln) != 0 || !write)
        return;
    int first = skip_labels(ln);
    if (first == ln->ntok)
        return;                                     /* labels only */
    cur_num = ln->num;
    if (ln->tok[first].text[0] == '.') {
        emit_directive(ln, first, sec, addr);
        return;
    }
    if (sec != SEC_TEXT) {
        error_at(ln->num, "an instruction in .data: instructions belong in .text");
        return;
    }
    int before = errors;
    pc = addr;
    assemble_instruction(ln, first, addr);
    if (errors == before && pc - addr != size)
        error_at(ln->num, "pass 1 counted %u bytes for this line, but pass 2 wrote %u",
                 (unsigned)size, (unsigned)(pc - addr));
}

/* ================================================================ YOUR PART (36.2) */

/*
 * TODO bytes: the distance in bytes from the instruction at pc to target,
 * as a signed number (target - pc). If it is below lo or above hi, call
 * error_at(cur_num, ...) (say how far it is and how far op reaches) and
 * return 0. Only the range is checked.
 */
int32_t branch_offset(uint32_t target, int64_t lo, int64_t hi, const char *op)
{
    (void)target; (void)lo; (void)hi; (void)op;
    todo("branch_offset() in pass2.c (36.2)");
    return 0;
}

/*
 * TODO bytes: split value into lui's upper 20 bits (*hi) and addi's 12
 * (*lo, -2048 to 2047), so that (*hi << 12) + *lo is value again, modulo
 * 2^32. addi sign-extends its 12 bits: when bit 11 of value is set, *lo is
 * negative and *hi is one more than value's upper 20 bits. *hi stays
 * within 20 bits: for 0xfffff800 and up it wraps to 0.
 */
void split_hi_lo(uint32_t value, uint32_t *hi, int32_t *lo)
{
    (void)value; (void)hi; (void)lo;
    todo("split_hi_lo() in pass2.c (36.2)");
}

/*
 * TODO bytes: if op is one of the course's pseudo-instructions, emit what
 * it stands for (README.md, "Checkpoint 3", has the table) and return 1;
 * otherwise return 0. ops[0..n-1] are its operands.
 */
int pseudo(const char *op, const struct opnd *ops, int n)
{
    (void)op; (void)ops; (void)n;
    todo("pseudo() in pass2.c (36.2)");
    return 0;
}

/*
 * TODO bytes: assemble the instruction at ln->tok[first], which starts at
 * addr (pc is already addr):
 *   1. an address that is not a multiple of 4 is an error;
 *   2. split_operands() takes the operands apart;
 *   3. a base instruction (find_spec) goes to base_instruction();
 *   4. otherwise pseudo(); if it is not a pseudo-instruction either, the
 *      mnemonic is unknown: an error.
 */
void assemble_instruction(const struct line *ln, int first, uint32_t addr)
{
    (void)ln; (void)first; (void)addr;
    todo("assemble_instruction() in pass2.c (36.2)");
}
