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
 * it for a few programs (README, "Counting").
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

/* How a statement ended. */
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
 * TODO walk-expr: a Frame with fn->slots slots (xcalloc), exec the body,
 * free the slots; the result is f.result if the body returned.
 * TODO walk: put each argument into its parameter's slot (the parameters
 * are fn->list, ND_DECL nodes with their slot); falling off the end
 * returns 0, as s2cc's code does.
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
 * TODO walk-expr: ND_NUM, ND_NEG, ND_BITNOT, ND_NOT, and the binary
 * operators, with rv32.h's rules. The left operand first, in its own
 * statement: C does not say which side of a + b is computed first, but
 * s2cc's code always does the left one first.
 * TODO walk: ND_VAR, ND_ASSIGN (its value is the value stored),
 * ND_AND and ND_OR (0 or 1; the right side only when it decides),
 * ND_CALL (the arguments left to right; then the program's own function,
 * or find_native's for putchar and sp_aligned).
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
 * TODO walk-expr: ND_BLOCK and ND_RETURN (a function's body is a block).
 * TODO walk: ND_EXPR, ND_EMPTY, ND_DECL (with no value, the slot keeps
 * what it had), ND_IF, ND_WHILE, ND_FOR (the step runs after the body
 * and after continue), ND_BREAK, ND_CONTINUE. A block stops at the first
 * statement that does not end NORMAL; a loop takes BROKE and CONTINUED;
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
