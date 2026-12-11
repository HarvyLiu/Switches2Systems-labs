/*
 * vm.h: the one header of Part 38's lab (given). Every file includes it.
 *
 *   walk.c      the tree-walk interpreter: runs the tree that your Part 37
 *               front end builds (tree-walk)
 *   chunk.c     a chunk of bytecode: dynamic arrays (vm-bytecode)
 *   debug.c     the disassembler (vm-bytecode)
 *   vm.c        the dispatch loop (vm-dispatch)
 *   compile.c   the tree -> bytecode (vm-project)
 *
 *   program.c   given: the function table, the natives, the opcode names
 *   bcload.c    given: reads a hand-written bytecode file (.bc)
 *   walk_main.c, vm_main.c   given: the command lines of s2walk and s2vm
 *
 * The front end (lex.c, parse.c, resolve.c, util.c, cc.h) is yours from
 * Part 37: the Makefile compiles it from ../compiler, unchanged.
 *
 * Values are int32_t and follow the RV32 rules of rv32.h, so that s2walk
 * and s2vm give what s2cc's code gives on your emulator.
 */
#ifndef VM_H
#define VM_H

#include <stdint.h>

#include "cc.h"

/* ------------------------------------------------- walk.c (tree-walk) */

/* Run the program's main and return its result. */
int32_t walk(Node *program);

/* How many nodes eval and exec have visited: one for every call of
   either. s2walk -s prints it. */
extern long long walk_visits;

/* ---------------------------------------------------------- bytecode */

/*
 * The instructions. Each is one opcode byte, then its operand bytes:
 *   k  1 byte: an index into the chunk's constant pool
 *   s  1 byte: a slot of this call (0 .. 255)
 *   f  1 byte: an index into the program's function table (0 .. 255)
 *   j  2 bytes, high byte first: an unsigned distance, counted from the
 *      byte after the operand
 */
typedef enum {
    OP_CONSTANT,       /* k   push constants[k] */
    OP_GET_LOCAL,      /* s   push slot s */
    OP_SET_LOCAL,      /* s   slot s = the top value; the value stays (= is an expression) */
    OP_POP,            /*     drop the top value */
    OP_NEG,            /*     top = -top */
    OP_BITNOT,         /*     top = ~top */
    OP_NOT,            /*     top = !top (1 if it was 0, else 0) */
    OP_ADD,            /*     pop b, pop a, push a + b */
    OP_SUB,            /*     ... a - b */
    OP_MUL,            /*     ... a * b */
    OP_DIV,            /*     ... a / b */
    OP_REM,            /*     ... a % b */
    OP_LT,             /*     ... a < b (1 or 0) */
    OP_LE,             /*     ... a <= b */
    OP_GT,             /*     ... a > b */
    OP_GE,             /*     ... a >= b */
    OP_EQ,             /*     ... a == b */
    OP_NE,             /*     ... a != b */
    OP_JUMP,           /* j   go forward j bytes */
    OP_JUMP_IF_FALSE,  /* j   pop v; if v is 0, go forward j bytes */
    OP_LOOP,           /* j   go back j bytes */
    OP_CALL,           /* f   call function f: its arguments are the top values */
    OP_RETURN,         /*     pop the result, end this call, push the result for the caller */
    OP_COUNT           /* how many opcodes there are (not an instruction) */
} OpCode;

/* "CONSTANT", "GET_LOCAL", ... by opcode (program.c). */
extern const char *const op_names[OP_COUNT];

typedef struct {
    int count, capacity;
    int32_t *values;
} ValueArray;

/* A chunk: the code of one function. A chunk that is all zeros is empty. */
typedef struct {
    int count, capacity;
    uint8_t *code;      /* the bytes: opcodes and operands */
    int *lines;         /* lines[i]: the source line of code[i] */
    ValueArray constants;
} Chunk;

/* A native function: C code the program can call (putchar, sp_aligned).
   args points at its arguments, the first one first. */
typedef int32_t (*Native)(int32_t *args);

typedef struct {
    char name[64];
    int arity;          /* parameters: they are slots 0 .. arity-1 */
    int slots;          /* all the slots of one call, parameters included */
    Chunk chunk;        /* its code; empty for a native or a function never defined */
    Native native;      /* putchar and sp_aligned; NULL for the program's own */
} Function;

/* The function table: CALL f calls items[f]. */
typedef struct {
    int count, capacity;
    Function *items;
} Program;

/* -------------------------------------------------- program.c (given) */

/* Add a function called name with arity parameters (all else zero) and
   return it. The table grows as it needs to: a pointer into it is good
   only until the next add_function. */
Function *add_function(Program *p, const char *name, int arity);

/* The index of the function called name, or -1. */
int find_function(const Program *p, const char *name);

/* The native called name (putchar, sp_aligned) and its arity, or NULL. */
Native find_native(const char *name, int *arity);

/* For every function with no code: if a native has its name, use it.
   s2vm calls this after compile and after reading a .bc file. */
void link_natives(Program *p);

/* ---------------------------------------------- chunk.c (vm-bytecode) */

void init_chunk(Chunk *c);                     /* an empty chunk */
void write_chunk(Chunk *c, uint8_t byte, int line);
int add_constant(Chunk *c, int32_t value);     /* returns its index */
void free_chunk(Chunk *c);                     /* frees it; it is then empty */

/* ---------------------------------------------- debug.c (vm-bytecode) */

/* Print one function: its header line, then every instruction. */
void disassemble_function(const Program *p, const Function *fn);

/* Print the instruction at offset (one line) and return the offset of
   the next one. p names the functions that CALL calls. */
int disassemble_instruction(const Program *p, const Chunk *c, int offset);

/* ------------------------------------------------- vm.c (vm-dispatch) */

/* Run function main_index of p and return its result. If trace is not
   0, call vm_trace (below) before every instruction. */
int32_t vm_run(Program *p, int main_index, int trace);

/* How many instructions vm_run has dispatched. s2vm -c prints it. */
extern long long vm_dispatches;

/* --------------------------------------------- compile.c (vm-project) */

/* The tree (after resolve) -> a function table with bytecode. */
void compile(Node *program, Program *out);

/* --------------------------------------------------- bcload.c (given) */

/* Read the .bc file at path into out. A mistake in it prints
   "FILE:LINE: error: ..." and exits with status 1. */
void bc_load(const char *path, Program *out);

/* -------------------------------------------------- vm_main.c (given) */

/* s2vm -T: print the stack, then the instruction at ip, which the VM is
   about to run. fn is the function running, depth its call depth (0 for
   main); stack is the bottom of the value stack, sp the next free place. */
void vm_trace(const Program *p, const Function *fn, int depth, const uint8_t *ip,
              const int32_t *stack, const int32_t *sp);

#endif
