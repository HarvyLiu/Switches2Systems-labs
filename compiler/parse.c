/*
 * parse.c: the parser. Recursive descent: one function per rule of the
 * grammar (README.md has the grammar, chapter by chapter), each reading
 * the tokens of its rule and returning the tree for them. Names are not
 * looked up here: resolve.c does that.
 *
 * Every TODO names the checkpoint it belongs to.
 */
#include <string.h>

#include "cc.h"
#include "util.h"

static Token *tok;   /* the next token to read */

/* A new node on the heap, all zero but its kind and line. */
static Node *new_node(NodeKind kind, int line)
{
    Node *n = xcalloc(1, sizeof *n);
    n->kind = kind;
    n->line = line;
    return n;
}

/* Is the next token this keyword or this punctuation? */
static int is(const char *s)
{
    return (tok->kind == TK_KEYWORD || tok->kind == TK_PUNCT) && strcmp(tok->text, s) == 0;
}

/* Read the token s, or stop with an error. */
static void expect(const char *s)
{
    if (!is(s))
        error_at(tok->line, "expected '%s' before '%s'", s, tok->text);
    tok = tok->next;
}

/* Read a name into dest (a char[64]), or stop with an error that says
 * what was wanted. */
static void expect_name(char *dest, const char *what)
{
    if (tok->kind != TK_IDENT)
        error_at(tok->line, "expected %s before '%s'", what, tok->text);
    strcpy(dest, tok->text);
    tok = tok->next;
}

/*
 * TODO return: the program  int main ( void ) { return NUMBER ; }  then
 * the end of the file: an ND_FUNC named main whose body is an ND_RETURN
 * whose lhs is an ND_NUM. Anything else is an error with the line of the
 * token where it goes wrong: another name than main (expect_name takes
 * any name, so check it before, on the name's line; until
 * compiler-functions only main is allowed),
 * and any token after the } (the next token must be TK_EOF). Each node
 * gets the line of its first token: new_node(KIND, tok->line) before
 * you read it.
 *
 * TODO unary: expressions with - ~ ! and parentheses: a function for the
 * unary rule that calls itself, and one for the primary rule.
 *
 * TODO binary: one function per precedence level, lowest first: equality
 * (== !=), relational (< <= > >=), additive (+ -), term (* / %), each a
 * loop that builds the tree to the left.
 *
 * TODO locals: a function's body becomes a list of items (ND_BLOCK, also
 * for a body that is only return N;, so gen walks body->list now):
 * declarations (int NAME; or int NAME = expr;) and statements (return,
 * an expression and ;, or just ;). Assignment, the lowest level, groups
 * from the right: a = b = 3. A name in an expression is an ND_VAR. An
 * ND_DECL gets the line of its int, an ND_ASSIGN the line of its =.
 *
 * TODO if: if/else, { } as a statement, && and || (two levels between
 * assignment and equality: || lowest).
 *
 * TODO loops: while, for (its first part a declaration, an expression or
 * nothing), break, continue.
 *
 * TODO functions: any number of functions with any names (the check for
 * main goes), each a definition or a declaration ending in ; (body NULL);
 * parse returns the first, the others linked through next. Parameters:
 * void, or int NAME, ... as ND_DECL nodes (each with the line of its int)
 * in the ND_FUNC's list, count of them; a ninth is an error on its int's
 * line, and () with no void is refused. In an expression a name followed
 * by ( is an ND_CALL (the line of the name; the arguments in list, count
 * of them); without ( it is an ND_VAR.
 */

Node *parse(Token *tokens)
{
    tok = tokens;
    Node *fn = new_node(ND_FUNC, tok->line);
    expect("int");
    expect_name(fn->name, "'main'");
    /* TODO return: the rest of the program (see above) */
    error_at(tok->line, "the parser is not written yet (TODO return in parse.c)");
    return fn;
}
