/*
 * s2as.h: s2as, the course's assembler for RV32IM (Part 36).
 *
 *   ./s2as -t PROG.s         print the tokens of every line (checkpoint 0)
 *   ./s2as -s PROG.s         print the symbol table (checkpoint 1)
 *   ./s2as PROG.s [OUT]      write OUT.text.bin and OUT.data.bin (36.2);
 *                            without OUT, PROG's name in the current folder
 *
 * One source file in, one program image out, for the course's memory map:
 * the code is loaded at 0x00010000 and the data at 0x00020000, as your
 * emulator loads them. So s2as also plays linker for its one file: after
 * pass 1 every label has its final address.
 *
 * Who writes what (README.md has the rules the tests check):
 *   given    main.c, util.c, the first half of pass2.c, this file
 *   36.1     tokens.c, symtab.c, pass1.c
 *   36.2     encode.c, the second half of pass2.c, image.c
 */
#ifndef S2AS_H
#define S2AS_H

#include <stdint.h>
#include <stdio.h>

/* ---------------------------------------------------------- the memory map */

#define TEXT_BASE 0x00010000u   /* .text starts here */
#define DATA_BASE 0x00020000u   /* .data starts here */
#define TEXT_MAX  0x00010000u   /* at most 64 KiB of code */
#define DATA_MAX  0x00060000u   /* at most 384 KiB of data */

enum section { SEC_TEXT, SEC_DATA };

/* ---------------------------------------------------------- limits */

#define MAX_LINE   256          /* fgets buffer: 254 characters, '\n', '\0' */
#define MAX_TOKENS 64           /* tokens on one line */
#define MAX_TEXT   128          /* a token's text: 127 characters and '\0' */
#define MAX_SYMS   1024         /* labels in one program */
#define NUM_MAX    0xffffffffLL /* the largest number a token may hold, either sign */

/* ---------------------------------------------------------- tokens (36.1) */

enum kind {
    T_NAME,     /* a mnemonic, register, label or directive: add  a0  loop  .word */
    T_NUM,      /* a number: 42  -4  0x10  0XFFFF8000 */
    T_STRING,   /* a string in double quotes, escapes kept as written */
    T_COMMA,    /* , */
    T_COLON,    /* : */
    T_LPAREN,   /* ( */
    T_RPAREN,   /* ) */
};

struct token {
    enum kind kind;
    char text[MAX_TEXT];        /* the characters as written, ending in '\0' */
    int64_t value;              /* T_NUM only: the number's value */
};

struct line {
    int num;                    /* the line's number in the file, from 1 */
    int ntok;                   /* how many tokens */
    struct token tok[MAX_TOKENS];
};

/* tokens.c (36.1) */
const char *kind_name(enum kind k);   /* "NAME", "NUM", "STRING", "COMMA", "COLON", "LPAREN", "RPAREN" */
int tokenize(const char *text, int num, struct line *ln);  /* 0, or -1 after error_at */
int read_line(FILE *f, int *num, struct line *ln);         /* 1: ln holds the next line; 0: end of file */

/* symtab.c (36.1) */
int define_label(const char *name, uint32_t addr, int line);  /* 0, or -1 after error_at */
int find_label(const char *name, uint32_t *addr);              /* 1 (and *addr) if defined, else 0 */
void print_symbols(void);                                      /* "%08x name" per label, in definition order */

/* pass1.c (36.1) */
extern int section;             /* SEC_TEXT or SEC_DATA: where the next line goes */
extern uint32_t counter[2];     /* the next address in .text and in .data */
void start_pass(void);                                   /* counters to their start, section .text */
int li_words(int64_t value);                             /* 1 or 2: the words li makes for value */
int skip_labels(const struct line *ln);                  /* index of the first token after the labels */
void count_line(const struct line *ln, int pass);        /* labels (pass 1), sections, counters */
int check_labels(const struct line *ln);                 /* pass 2: 0, or -1 after error_at */

/* ---------------------------------------------------------- 36.2 */

/* encode.c (36.2): put the fields of each format together. The fields are
   already checked: registers 0..31, immediates in range. */
uint32_t enc_r(uint32_t opcode, uint32_t rd, uint32_t f3, uint32_t rs1, uint32_t rs2, uint32_t f7);
uint32_t enc_i(uint32_t opcode, uint32_t rd, uint32_t f3, uint32_t rs1, int32_t imm);
uint32_t enc_s(uint32_t opcode, uint32_t f3, uint32_t rs1, uint32_t rs2, int32_t imm);
uint32_t enc_b(uint32_t opcode, uint32_t f3, uint32_t rs1, uint32_t rs2, int32_t imm);
uint32_t enc_u(uint32_t opcode, uint32_t rd, uint32_t imm20);
uint32_t enc_j(uint32_t opcode, uint32_t rd, int32_t imm);

/* pass2.c, the given half */
struct spec;                    /* one base instruction: name, format, opcode, funct3, funct7 */
struct opnd {                   /* one operand: the tokens between two commas */
    const struct token *tok;
    int ntok;
};
#define MAX_OPS 8
extern uint32_t pc;             /* pass 2: the address emit() writes the next word at */
extern int cur_num;             /* pass 2: the number of the line being assembled */
void pass2_line(const struct line *ln, int write);       /* pass 2 for one line (main.c calls it) */
void emit(uint32_t word);                                /* store a word at pc, then pc += 4 */
const struct spec *find_spec(const char *name);          /* a base instruction, or NULL */
int split_operands(const struct line *ln, int first, struct opnd *ops);  /* count, or -1 after error_at */
int nops_is(int n, int want, const char *op, const char *usage);         /* 1, or 0 after error_at */
int reg_op(const struct opnd *o);                        /* a register 0..31 (0 after error_at) */
int64_t num_op(const struct opnd *o, int64_t lo, int64_t hi, const char *what);  /* (0 after error_at) */
void mem_op(const struct opnd *o, int32_t *off, int *base);  /* "8(sp)" or "(sp)" */
uint32_t label_op(const struct opnd *o);                 /* a label's address (pc after error_at) */
void base(const char *name, int rd, int rs1, int rs2, int32_t imm);  /* emit one base instruction */
void base_instruction(const struct spec *s, const struct opnd *ops, int n);  /* check and emit */

/* pass2.c, your half (36.2) */
int32_t branch_offset(uint32_t target, int64_t lo, int64_t hi, const char *op);
void split_hi_lo(uint32_t value, uint32_t *hi, int32_t *lo);
int pseudo(const char *op, const struct opnd *ops, int n);  /* 1 if op is a pseudo-instruction */
void assemble_instruction(const struct line *ln, int first, uint32_t addr);

/* image.c (36.2) */
extern uint8_t text_bytes[TEXT_MAX];
extern uint32_t text_size;      /* bytes of .text so far */
extern uint8_t data_bytes[DATA_MAX];
extern uint32_t data_size;      /* bytes of .data so far */
void put_bytes(int sec, uint32_t addr, uint32_t value, int n);  /* the low n bytes, little-endian */
int write_image(const char *out);                       /* 0, or -1 after perror */

/* ---------------------------------------------------------- util.c (given) */

extern const char *src_name;    /* the source file's name, for messages */
extern int errors;              /* how many errors error_at has printed */
void error_at(int num, const char *fmt, ...);            /* "FILE:LINE: error: ..." on stderr */
void todo(const char *what);                             /* the starter's stubs: say so, exit 3 */
int parse_reg(const char *name);                         /* 0..31, or -1 if not a register */
int directive_size(const struct line *ln, int first, uint32_t addr);  /* bytes, or -1 after error_at */
void emit_directive(const struct line *ln, int first, int sec, uint32_t addr);  /* pass 2: the bytes */
int string_bytes(const struct token *t, char *out, int max);          /* a .string's bytes */

#endif
