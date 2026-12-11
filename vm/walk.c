/*
 * walk.c: a tree-walk interpreter for s2cc's language (tree-walk). It
 * runs the tree that your Part 37 front end builds, directly: no
 * assembly, no emulator.
 *
 * resolve.c has already given every variable a slot number, so the
 * variables of one call are an array of fn->slots values: no names at run
 * time. eval returns an expression's value; exec runs a statement and
 * returns how it ended (Flow), so that break, continue and return can
 * leave the blocks and loops around them.
 *
 * Count one visit at the start of every call of eval and of exec
 * (walk_visits++): s2walk -s prints the total, and the checker compares
 * it for a few programs (README, "Counting"). Each time the run reaches
 * a node is one call of eval or exec, and nothing else counts:
 * run_function and the natives are not visits, a parameter's ND_DECL is
 * never visited, and ND_ASSIGN evaluates only its right side (the
 * variable on its left is just a slot number).
 *
 * The values are int32_t. Every operator follows rv32.h or gives 0 or 1
 * (the comparisons, signed as RV32's slt is; !, && and ||), as s2cc's
 * code does; nothing here may do what C leaves undefined (UBSan stops
 * the tool).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cc.h"
#include "util.h"
#include "rv32.h"
#include "vm.h"

long long walk_visits;

static Node *program;          /* the first function; the others through next */

/* How a statement ended: NORMAL (go on with the next one), or with break,
   continue or return still on their way out. Each is taken (consumed) by
   one place only: BROKE and CONTINUED by the nearest loop around them,
   RETURNED by run_function (it passes through every block and loop on
   the way). */
typedef enum { NORMAL, BROKE, CONTINUED, RETURNED } Flow;

/* One call in progress. */
typedef struct {
    int32_t *slot;             /* this call's variables, by slot number */
    int32_t result;            /* set by return */
} Frame;

static int32_t eval(Node *n, Frame *f);
static Flow exec(Node *n, Frame *f);

/* Stop with a message: this part is not written yet. */
static void todo(const char *checkpoint, const char *what)
{
    fprintf(stderr, "s2walk: TODO %s: %s in walk.c is not written yet\n", checkpoint, what);
    exit(4);
}

/* The definition of a function (the one with a body), or NULL. */
static Node *find_definition(const char *name)
{
    for (Node *fn = program; fn; fn = fn->next)
        if (fn->body && strcmp(fn->name, name) == 0)
            return fn;
    return NULL;
}

/*
 * Run fn with these argument values and return its result.
 * TODO walk-expr: a Frame with fn->slots slots, all 0 (xcalloc(count,
 * size) from util.h, Part 37's calloc that never returns NULL;
 * a function with no variables has 0 slots, and calloc may answer NULL
 * for 0 bytes, so ask for at least 1), exec the body (fn->body, a block),
 * free the slots; the result is f.result if the body returned.
 * TODO walk: put each argument into its parameter's slot (the parameters
 * are fn->list, ND_DECL nodes with their slot; args[0] is the first);
 * falling off the end returns 0, for main and every other function, as
 * s2cc's code does (its li a0, 0 before the return label).
 * Optional: each call of the program is a C recursion here, so a very
 * deep one runs out of C stack (AddressSanitizer
 * stops it with a stack-overflow report). The course's walker stops
 * first, cleanly: when a call would make more than 5000 calls in progress
 * (main is one), it prints "s2walk: more than 5000 calls in progress" on
 * stderr and exits with status 3. No test needs it.
 */
static int32_t run_function(Node *fn, int32_t *args)
{
    (void)fn;
    (void)args;
    (void)eval;   /* (these lines only keep gcc from warning that the */
    (void)exec;   /*  starter never calls them: delete them) */
    todo("walk-expr", "run_function");
    return 0;
}

/*
 * eval: the value of an expression.
 * TODO walk-expr: ND_NUM (value is an int64_t: keep its low 32 bits, as
 * s2cc's li does), ND_NEG, ND_BITNOT, ND_NOT, and the binary operators,
 * with rv32.h's rules. The left operand first, in its own statement: C
 * does not say which side of a + b is computed first, but s2cc's code
 * always does the left one first (tests/rv32/assign_order.c).
 * TODO walk: ND_VAR (its slot in this call's array), ND_ASSIGN (store
 * into the slot of lhs; its value is the value stored), ND_AND and ND_OR
 * (0 or 1; the right side only when the left does not decide),
 * ND_CALL (the arguments left to right, each value into an array, at
 * most 8; then the program's own function with a body, find_definition,
 * or else the native find_native gives for putchar or sp_aligned: call
 * it with the same array. sp_aligned answers 1: there is no RV32 stack
 * pointer here to check. A function that is declared but never defined
 * is neither: the course's walker prints "s2walk: FILE:LINE: 'f' has no
 * definition to run" on stderr and exits with status 3; no test calls
 * one).
 */
static int32_t eval(Node *n, Frame *f)
{
    (void)n;
    (void)f;
    todo("walk-expr", "eval");
    return 0;
}

/*
 * exec: run a statement and say how it ended.
 * TODO walk-expr: ND_BLOCK (its items in list, linked through next) and
 * ND_RETURN (set f->result; a function's body is a block).
 * TODO walk: ND_EXPR, ND_EMPTY, ND_DECL (init's value into its slot; with
 * no init, the slot keeps
 * what it had: s2cc's code stores nothing there either; see
 * tests/extra/no_init.c), ND_IF, ND_WHILE, ND_FOR (init is a statement or
 * NULL; cond and step are expressions or NULL, and no cond means
 * forever; the step runs after the body and after continue), ND_BREAK,
 * ND_CONTINUE. A block stops at the first statement that does not end
 * NORMAL and ends the same way; a loop takes BROKE (the loop ends) and
 * CONTINUED (the next round) and ends NORMAL, but passes RETURNED on;
 * run_function takes RETURNED.
 */
static Flow exec(Node *n, Frame *f)
{
    (void)n;
    (void)f;
    todo("walk-expr", "exec");
    return NORMAL;
}

/* Run the program's main (walk_main.c has checked there is one). */
int32_t walk(Node *prog)
{
    program = prog;
    return run_function(find_definition("main"), NULL);
}
