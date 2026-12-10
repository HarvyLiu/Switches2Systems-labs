/*
 * resolve.c: the pass between the parser and the code generator (from
 * compiler-locals on). It walks the whole tree once, before any assembly
 * is written:
 *   - it gives every declared variable its own stack slot (0, 1, 2, ... in
 *     the order the declarations come; in compiler-functions the
 *     parameters come first) and writes it into the ND_DECL node and into
 *     every ND_VAR that means that variable;
 *   - it counts the slots of each function (ND_FUNC's slots), so the code
 *     generator knows the frame's size before it prints the prologue;
 *   - it finds the errors a parser cannot see (README.md lists them).
 *
 * Until compiler-locals there are no names, so there is nothing to do.
 * Every TODO names the checkpoint it belongs to.
 */
#include <string.h>

#include "cc.h"
#include "util.h"

/*
 * The scopes, as a chain: each scope is a linked list of its names, and
 * points to the scope around it. A use of a name looks in the innermost
 * scope first, then outward. A shape you can use:
 */
typedef struct Var Var;
struct Var {                 /* one name in one scope */
    const char *name;
    int slot;
    Var *next;
};

typedef struct Scope Scope;
struct Scope {
    Var *vars;               /* the names declared in this scope */
    Scope *up;               /* the scope around it; NULL for the outermost */
};

/*
 * TODO locals: walk each function's body. A declaration gets the next
 * slot of its function (declare it first, then walk its initializer, as
 * C does); a second declaration of a name in the same scope is an error.
 * Each ND_VAR gets the slot of the nearest declaration of its name; none
 * is an error. The left side of = must be an ND_VAR. Store the count in
 * the ND_FUNC's slots. One function has at most 506 slots (the frame must
 * fit addi's immediate): the 507th declaration is the error. One scope
 * is enough until compiler-if.
 *
 * TODO if: a block (ND_BLOCK) is a scope of its own: enter one, walk the
 * items, leave it. A use looks in the innermost scope, then outward;
 * "declared twice" looks in the innermost scope only. Slots are never
 * given back: a later block gets new ones, and slots counts them all.
 *
 * TODO loops: a for loop is a scope too (around its first part and its
 * body). break and continue outside any loop are errors.
 *
 * TODO functions: the parameters are slots 0, 1, ... and share one scope
 * with the body's own declarations (the body's { opens no scope of its
 * own); slots counts both. Keep a list of the functions declared so far
 * (name, number of parameters, defined yet?), walking the functions in
 * file order, and add a function to it before its body, so it may call
 * itself. Check the rules in README.md: two declarations with different
 * parameter counts (the names may differ), or two definitions (on the line
 * of the later one's int); at a call, on the line of the called name: a
 * variable called as a function, a function not declared before the call,
 * a wrong number of arguments; a function used as a variable (on that
 * name's line). A visible variable hides a function of the same name:
 * look for a variable first, at a use and at a call.
 */

void resolve(Node *program)
{
    (void)program;   /* TODO locals */
}
