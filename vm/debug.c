/*
 * debug.c: the disassembler (vm-bytecode). s2vm -d prints every function
 * with disassemble_function; s2vm -T prints each instruction with
 * disassemble_instruction before the VM runs it. The format is fixed, so
 * that the checker can compare your output with tests/bytecode/NAME.dis
 * (README, "The output formats").
 *
 * TODO disasm: the two functions. op_names (program.c) has each
 * instruction's name; vm.h says which operand each takes and how wide it
 * is. The README's "vm-bytecode" section says what each number is (the
 * header's, CALL's name, a jump's distance and target).
 */
#include <stdio.h>
#include <stdlib.h>

#include "vm.h"

/* Stop with a message: this function is not written yet. */
static void todo(const char *what)
{
    fprintf(stderr, "TODO disasm: %s in debug.c is not written yet\n", what);
    exit(4);
}

/* Print the instruction at offset, on one line, and return the offset of
   the next instruction. */
int disassemble_instruction(const Program *p, const Chunk *c, int offset)
{
    (void)p, (void)c;
    todo("disassemble_instruction");
    return offset + 1;
}

/* Print the header line of fn, then each of its instructions. */
void disassemble_function(const Program *p, const Function *fn)
{
    (void)p, (void)fn;
    todo("disassemble_function");
}
