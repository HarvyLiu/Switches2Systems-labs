/*
 * compile.c: the tree (after resolve) -> bytecode (vm-project). It has
 * the shape of your gen.c: one walk over the tree, expressions in
 * post-order. Where gen.c printed "push, compute, pop, add", this writes
 * one ADD; where gen.c printed a label for GNU as to find, this writes a
 * jump with its distance left blank, and fills it in (patches it) once it
 * reaches the target.
 *
 * TODO compile-expr: every function name gets an index in out
 * (add_function, in the order the functions come; a name declared and
 * then defined keeps one index); each function with a body gets its
 * slots and its code: the statements, then CONSTANT 0 and RETURN, since
 * falling off the end returns 0 as in s2cc's code. Expressions: numbers
 * (CONSTANT), - ~ !, the binary operators.
 * TODO compile: variables (GET_LOCAL, SET_LOCAL, POP), if/else, && and ||
 * (0 or 1), while, for, break, continue: forward jumps patched when their
 * target is reached; LOOP back.
 * TODO compile-functions: calls (the arguments left to right, then CALL).
 * TODO limits: refuse with error_at what the bytecode cannot hold: more
 * than 256 functions, slots or constants in one function, and a jump of
 * more than 65535 bytes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cc.h"
#include "util.h"
#include "vm.h"

void compile(Node *program, Program *out)
{
    (void)program, (void)out;
    fprintf(stderr, "TODO compile-expr: compile in compile.c is not written yet\n");
    exit(4);
}
