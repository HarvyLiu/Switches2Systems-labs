/*
 * main.c: the driver of s2cc, the course's C compiler (given).
 *
 *   ./s2cc FILE.c -o FILE.s   compile FILE.c to RV32 assembly in FILE.s
 *   ./s2cc -t FILE.c          print the tokens, one per line, and stop
 *   ./s2cc -a FILE.c          print the tree (after resolve), and stop
 *
 * Exit status: 0 when it worked; 1 for an error in the C source (the
 * message is "FILE:LINE: error: ..." on stderr, and no FILE.s is left
 * behind); 2 when a file cannot be read or written, or the command line
 * is wrong.
 *
 * The output file is opened only after the whole program has been read,
 * parsed and checked, so an error in the source never leaves a FILE.s.
 * An older FILE.s of the same name is removed first, so a refused program
 * never leaves an earlier run's FILE.s behind either.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cc.h"
#include "util.h"

static void usage(void)
{
    fprintf(stderr, "usage: s2cc FILE.c -o FILE.s\n"
                    "       s2cc -t FILE.c   (the tokens)\n"
                    "       s2cc -a FILE.c   (the tree)\n");
    exit(2);
}

/* -t: one token per line: its line, its kind, its text. */
static void print_tokens(Token *t)
{
    static const char *kinds[] = { "number", "name", "keyword", "punct", "end" };
    for (; t; t = t->next) {
        if (t->kind == TK_EOF)
            printf("%3d  %s\n", t->line, kinds[t->kind]);
        else
            printf("%3d  %-7s  %s\n", t->line, kinds[t->kind], t->text);
    }
}

/* -a: the tree, one node per line, children indented under their parent. */
static const char *node_names[] = {
    [ND_FUNC] = "FUNC", [ND_RETURN] = "RETURN", [ND_NUM] = "NUM",
    [ND_NEG] = "NEG -", [ND_BITNOT] = "BITNOT ~", [ND_NOT] = "NOT !",
    [ND_ADD] = "ADD +", [ND_SUB] = "SUB -", [ND_MUL] = "MUL *",
    [ND_DIV] = "DIV /", [ND_REM] = "REM %",
    [ND_LT] = "LT <", [ND_LE] = "LE <=", [ND_GT] = "GT >", [ND_GE] = "GE >=",
    [ND_EQ] = "EQ ==", [ND_NE] = "NE !=",
    [ND_BLOCK] = "BLOCK", [ND_DECL] = "DECL", [ND_VAR] = "VAR",
    [ND_ASSIGN] = "ASSIGN =", [ND_EXPR] = "EXPR", [ND_EMPTY] = "EMPTY",
    [ND_IF] = "IF", [ND_AND] = "AND &&", [ND_OR] = "OR ||",
    [ND_WHILE] = "WHILE", [ND_FOR] = "FOR", [ND_BREAK] = "BREAK",
    [ND_CONTINUE] = "CONTINUE", [ND_CALL] = "CALL",
};

static void print_node(Node *n, int depth, const char *role);

static void print_list(Node *first, int depth, const char *role)
{
    for (Node *n = first; n; n = n->next)
        print_node(n, depth, role);
}

static void print_node(Node *n, int depth, const char *role)
{
    if (!n)
        return;
    printf("%*s", 2 * depth, "");
    if (role)
        printf("%s: ", role);
    if ((unsigned)n->kind < sizeof node_names / sizeof node_names[0] && node_names[n->kind])
        printf("%s", node_names[n->kind]);
    else
        printf("?%d", (int)n->kind);
    switch (n->kind) {
    case ND_NUM:
        printf(" %lld", (long long)n->value);
        break;
    case ND_FUNC:
        printf(" %s", n->name);
        if (n->count)
            printf(" (%d parameters)", n->count);
        if (!n->body)
            printf(" (declaration)");
        else
            printf(" (slots %d)", n->slots);
        break;
    case ND_DECL:
    case ND_VAR:
        printf(" %s (slot %d)", n->name, n->slot);
        break;
    case ND_CALL:
        printf(" %s (%d arguments)", n->name, n->count);
        break;
    default:
        break;
    }
    printf("   [line %d]\n", n->line);
    if (n->kind != ND_CALL)          /* a call's list is its arguments */
        print_list(n->list, depth + 1, n->kind == ND_FUNC ? "param" : NULL);
    else
        print_list(n->list, depth + 1, "arg");
    print_node(n->init, depth + 1, "init");
    print_node(n->cond, depth + 1, "cond");
    print_node(n->then, depth + 1, "then");
    print_node(n->els, depth + 1, "else");
    print_node(n->step, depth + 1, "step");
    print_node(n->lhs, depth + 1, NULL);
    print_node(n->rhs, depth + 1, NULL);
    print_node(n->body, depth + 1, n->kind == ND_FUNC ? NULL : "body");
}

int main(int argc, char **argv)
{
    int show_tokens = 0, show_tree = 0;
    const char *in = NULL, *out = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-t") == 0)
            show_tokens = 1;
        else if (strcmp(argv[i], "-a") == 0)
            show_tree = 1;
        else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
            out = argv[++i];
        else if (argv[i][0] != '-' && !in)
            in = argv[i];
        else
            usage();
    }
    if (!in || show_tokens + show_tree > 1 || (!show_tokens && !show_tree && !out))
        usage();
    if (out && strcmp(in, out) == 0)   /* it would remove the source */
        usage();

    src_name = in;
    char *text = read_file(in);
    if (out)
        remove(out);
    Token *tokens = lex(text);
    if (show_tokens) {
        print_tokens(tokens);
        return 0;
    }
    Node *program = parse(tokens);
    resolve(program);
    if (show_tree) {
        print_list(program, 0, NULL);
        return 0;
    }
    FILE *f = open_output(out);
    gen(program, f);
    close_output();
    return 0;
}
