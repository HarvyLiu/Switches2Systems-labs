/*
 * cc.h: the two data structures of s2cc, the course's C compiler. Every
 * file of the compiler includes it.
 *
 *   lex.c      text   -> tokens   (a linked list of Token)
 *   parse.c    tokens -> a tree   (Node, one struct for every kind)
 *   resolve.c  the tree: names to stack slots, and the errors a parser
 *              cannot see (from compiler-locals on)
 *   gen.c      the tree -> RV32 assembly text
 *
 * The tree lives in this header, not in gen.c, so that another back end
 * (an interpreter, say) can use lex.c and parse.c as they are.
 *
 * Every kind a later chapter needs is listed here already, under the
 * chapter that adds it. Until you reach that chapter, your code never
 * makes a node of that kind.
 */
#ifndef CC_H
#define CC_H

#include <stdint.h>
#include <stdio.h>

/* ------------------------------------------------------------ tokens */

typedef enum {
    TK_NUM,      /* a number: 42 */
    TK_IDENT,    /* a name: main, x, count */
    TK_KEYWORD,  /* a name the language keeps for itself: int, return, ... */
    TK_PUNCT,    /* punctuation and operators: ( ) { } ; - <= && ... */
    TK_EOF,      /* the end of the file: always the last token */
} TokenKind;

typedef struct Token Token;
struct Token {
    TokenKind kind;
    char text[64];   /* the token as written: "return", "main", "<=", "42";
                        "end of file" for TK_EOF */
    int64_t value;   /* TK_NUM: its value */
    int line;        /* the line it is on, counting from 1 */
    Token *next;     /* the next token; NULL after TK_EOF */
};

/* The keywords, by chapter:
 *   compiler-1     int void return
 *   compiler-if    if else
 *   compiler-loops while for break continue
 */

/* -------------------------------------------------------------- tree */

typedef enum {
    /* compiler-1 */
    ND_FUNC,      /* a function: name, body; compiler-functions: list holds
                     the parameters, and body is NULL for a declaration */
    ND_RETURN,    /* return lhs; */
    ND_NUM,       /* a number: value */

    /* compiler-unary */
    ND_NEG,       /* -lhs */
    ND_BITNOT,    /* ~lhs */
    ND_NOT,       /* !lhs */

    /* compiler-binary: lhs OP rhs */
    ND_ADD, ND_SUB, ND_MUL, ND_DIV, ND_REM,   /* + - * / % */
    ND_LT, ND_LE, ND_GT, ND_GE,               /* < <= > >= */
    ND_EQ, ND_NE,                             /* == != */

    /* compiler-locals */
    ND_BLOCK,     /* a list of items (list); a function's body.
                     compiler-if: also a { } statement */
    ND_DECL,      /* int name; or int name = init; slot */
    ND_VAR,       /* a variable used in an expression: name, slot */
    ND_ASSIGN,    /* lhs = rhs */
    ND_EXPR,      /* an expression statement: lhs; */
    ND_EMPTY,     /* the empty statement: ; */

    /* compiler-if */
    ND_IF,        /* if (cond) then; or if (cond) then else els */
    ND_AND,       /* lhs && rhs */
    ND_OR,        /* lhs || rhs */

    /* compiler-loops */
    ND_WHILE,     /* while (cond) body */
    ND_FOR,       /* for (init; cond; step) body; init is an ND_DECL, an
                     ND_EXPR or NULL; cond and step may be NULL;
                     step is the bare expression, no ND_EXPR */
    ND_BREAK,     /* break; */
    ND_CONTINUE,  /* continue; */

    /* compiler-functions */
    ND_CALL,      /* name(arguments): the arguments in list, count of them */
} NodeKind;

typedef struct Node Node;
struct Node {
    NodeKind kind;
    int line;        /* for error messages: the line of its first token;
                        a binary operator's node, the operator's line */
    int64_t value;   /* ND_NUM */
    char name[64];   /* ND_FUNC, ND_DECL, ND_VAR, ND_CALL */
    Node *lhs;       /* the operand of a unary operator, the left one of a
                        binary operator; ND_RETURN and ND_EXPR: the
                        expression */
    Node *rhs;       /* the right operand */
    Node *body;      /* ND_FUNC, ND_WHILE, ND_FOR */
    Node *init;      /* ND_DECL (NULL if none), ND_FOR */
    Node *cond;      /* ND_IF, ND_WHILE, ND_FOR */
    Node *then;      /* ND_IF */
    Node *els;       /* ND_IF: NULL if there is no else */
    Node *step;      /* ND_FOR */
    Node *list;      /* the first of a list, linked through next: ND_BLOCK
                        its items, ND_CALL its arguments, ND_FUNC its
                        parameters (ND_DECL nodes) */
    int count;       /* ND_CALL: how many arguments; ND_FUNC: how many
                        parameters */
    int slot;        /* ND_DECL, ND_VAR: the variable's stack slot (0, 1,
                        2, ...), set by resolve */
    int slots;       /* ND_FUNC: how many slots the function needs, set by
                        resolve */
    Node *next;      /* the next one in a list: the next function, block
                        item, argument or parameter */
};

/* -------------------------------------------------------- the passes */

Token *lex(const char *src);          /* lex.c */
Node *parse(Token *tokens);           /* parse.c: the first function; the
                                         others follow through next */
void resolve(Node *program);          /* resolve.c */
void gen(Node *program, FILE *out);   /* gen.c */

#endif
