/*
 * vm.c: the dispatch loop (vm-dispatch). Fetch the opcode byte, decode it
 * with a switch, execute it on the value stack: the loop of your Part 16
 * emulator's step, with a stack in place of registers.
 *
 * TODO dispatch: vm_run. A value stack (an array, and sp: the next free
 * place), ip (the next byte to fetch), and a loop that runs one
 * instruction per pass: if trace is not 0, first call vm_trace (vm.h);
 * count it in vm_dispatches; fetch the opcode; switch on it. Every opcode
 * of vm.h except CALL into one of the program's own functions: main's
 * slots are the bottom of the stack (zeros at first); RETURN in main ends
 * the run with the value it pops; CALL to a native (putchar) pops its
 * arguments and pushes its result.
 * TODO compile-functions: CALL into a function with code, and RETURN from
 * it: a frame for each call in progress (its function, where its slots
 * start on the stack, and where its caller goes on).
 */
#include <stdio.h>
#include <stdlib.h>

#include "vm.h"
#include "rv32.h"

long long vm_dispatches;

int32_t vm_run(Program *p, int main_index, int trace)
{
    (void)p, (void)main_index, (void)trace;
    fprintf(stderr, "TODO dispatch: vm_run in vm.c is not written yet\n");
    exit(4);
}
