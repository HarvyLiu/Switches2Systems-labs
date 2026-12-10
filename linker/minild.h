/*
 * minild.h: the course's tiny static linker for RV32 object files.
 *
 * minild.c is given: it reads and checks the files, lays out the sections
 * the way link.ld does, collects the symbols, finds every relocation entry
 * and writes the two image files. You write the parts the chapters teach:
 *
 *   elfshow.c   checkpoint A (elf): print the ELF header, the section
 *               headers and the symbol table, as readelf does
 *   link.c      checkpoint B (relocation): define(), the rule for strong
 *               and weak symbols
 *               checkpoint C: the five field writers
 *               checkpoint D: relocate(), one relocation entry
 *
 * Types and constants such as Elf32_Ehdr, Elf32_Shdr, Elf32_Sym, SHT_SYMTAB,
 * STB_WEAK and R_RISCV_HI20 come from <elf.h>, glibc's copy of the ELF
 * definitions.
 */
#ifndef MINILD_H
#define MINILD_H

#include <elf.h>
#include <stddef.h>
#include <stdint.h>

/* ------------------------------------------------ checkpoint A: elfshow.c */

/*
 * Each one gets a whole file in memory: file[0] is its first byte and size
 * is its length. minild.c has already checked that it is a 32-bit
 * little-endian ELF file, that every section header, section, symbol and
 * name lies inside those size bytes, and that the string tables end with a
 * zero byte. So you may point a struct at any offset the file gives.
 */
void show_header(const uint8_t *file, size_t size);    /* minild -h */
void show_sections(const uint8_t *file, size_t size);  /* minild -S */
void show_symbols(const uint8_t *file, size_t size);   /* minild -s */

/* Names for numbers, spelled the way readelf prints them (given). */
const char *section_type_name(uint32_t sh_type);   /* SHT_SYMTAB: "SYMTAB" */
const char *symbol_type_name(unsigned st_type);    /* STT_FUNC: "FUNC" */
const char *symbol_bind_name(unsigned st_bind);    /* STB_WEAK: "WEAK" */

/* ------------------------------------------- checkpoints B to D: link.c */

/* One global symbol of the whole link (given: the table and its search). */
struct global {
    const char *name;
    uint32_t addr;      /* its final address, once defined */
    int defined;        /* 0 until some file defines it */
    int weak;           /* 1 if that definition is weak */
    const char *file;   /* the file whose definition counts */
};

/* The entry for name, or NULL if no file has mentioned it yet. */
struct global *find_global(const char *name);
/* A new entry for name, not yet defined. */
struct global *add_global(const char *name);
/* Report two strong definitions of name: the one in file, and the one
   first_file made earlier. The link fails (exit 1). */
void multiple_definition(const char *name, const char *file, const char *first_file);

/* B. file defines name at addr (weak: 1 for a weak definition). */
void define(const char *name, uint32_t addr, int weak, const char *file);

/* C. Each returns insn with its immediate field replaced by value. */
uint32_t u_type(uint32_t insn, uint32_t value);  /* %hi(value): lui, auipc */
uint32_t i_type(uint32_t insn, uint32_t value);  /* %lo(value): addi, lw, jalr */
uint32_t s_type(uint32_t insn, uint32_t value);  /* %lo(value): sw */
uint32_t b_type(uint32_t insn, uint32_t value);  /* an offset: beq, bne, ... */
uint32_t j_type(uint32_t insn, uint32_t value);  /* an offset: jal */

/* D. Apply one relocation entry: type is its R_RISCV_ type, P the address
   being patched, S the symbol's address, A the addend; where points at
   the bytes at P in the image. Return 0, or -1 for a type it does not
   handle. */
int relocate(unsigned type, uint32_t P, uint32_t S, uint32_t A, uint8_t *where);

/* Read and write a 32-bit little-endian word (given). */
uint32_t read32(const uint8_t *p);
void write32(uint8_t *p, uint32_t value);

#endif
