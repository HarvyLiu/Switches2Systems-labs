/*
 * gen.c: the code generator. It walks the tree and prints RV32 assembly
 * for GNU as, straight from the tree. README.md shows the code each kind
 * of node gets.
 *
 * Every TODO names the checkpoint it belongs to.
 */
#include <stdarg.h>

#include "cc.h"
#include "util.h"

static FILE *out;   /* the output file */

/* One instruction or directive, like printf: 4 spaces, the text, a
 * newline. For a label, print it yourself at the start of the line. */
static void emit(const char *fmt, ...)
{
    va_list ap;
    fprintf(out, "    ");
    va_start(ap, fmt);
    vfprintf(out, fmt, ap);
    va_end(ap);
    fprintf(out, "\n");
}

/*
 * TODO return: for main, .globl main and the label main:, then the return
 * value's code (li a0, N) and ret.
 *
 * TODO unary: post-order: the operand's code, then neg, not or seqz on a0.
 *
 * TODO binary: the left side's code, push a0 (16 bytes: addi sp, sp, -16
 * and sw a0, 0(sp)), the right side's code, pop into t0 (lw t0, 0(sp) and
 * addi sp, sp, 16), then the operator on t0 (left) and a0 (right).
 *
 * TODO locals: a frame for every function: SIZE = 4 * (2 + fn->slots)
 * rounded up to a multiple of 16; the prologue addi sp, sp, -SIZE,
 * sw ra, SIZE-4(sp), sw s0, SIZE-8(sp), addi s0, sp, SIZE; slot k at
 * -12-4k(s0). return jumps to .Lreturn_NAME; falling off the end of main
 * returns 0 (li a0, 0 just before that label); the epilogue after the
 * label. Variables, = and declarations with a value.
 *
 * TODO if: one label counter for the whole file; a node takes its number
 * before its children's code. if/else, blocks, && and ||.
 *
 * TODO loops: while and for, and a stack of the loops around the current
 * statement for break and continue: push a loop when its code starts, pop
 * it when its code ends. continue in a for goes to the step.
 *
 * TODO functions: every function with a body (declarations print
 * nothing), each with its own .Lreturn_NAME (keep li a0, 0 before it);
 * the label counter is never reset between functions; after the
 * prologue, parameter i stored from ai into its slot (sw a0, -12(s0),
 * sw a1, -16(s0), ...); calls: each argument's code and a 16-byte push,
 * left to right, then pops into a(n-1) ... a0, then call NAME.
 */
static void gen_function(Node *fn)
{
    (void)fn;   /* TODO return */
}

void gen(Node *program, FILE *f)
{
    out = f;
    emit(".text");
    for (Node *fn = program; fn; fn = fn->next)
        if (fn->body)
            gen_function(fn);
}
