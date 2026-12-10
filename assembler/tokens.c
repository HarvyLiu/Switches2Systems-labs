/*
 * tokens.c (yours, 36.1, checkpoint 0): read the source one line at a time
 * and split each line into tokens. README.md, "Checkpoint 0", has every
 * rule the tests check; s2as.h has the types and the limits.
 *
 * Write the character tests by hand: c >= '0' && c <= '9', and so on (no
 * <ctype.h>, no strtol). Read each character as an unsigned char first, so
 * that a byte above 127 is the same number on every machine:
 *     const unsigned char *s = (const unsigned char *)text;
 */
#include <string.h>
#include "s2as.h"

/* TODO tokens: the name s2as -t prints for each kind (a switch). */
const char *kind_name(enum kind k)
{
    (void)k;
    todo("kind_name() in tokens.c (36.1)");
    return "?";
}

/*
 * TODO tokens: split text (one line, maybe ending in '\n') into ln->tok,
 * set ln->num to num and ln->ntok to the number of tokens. On a mistake,
 * call error_at(num, ...) once and return -1; otherwise return 0.
 */
int tokenize(const char *text, int num, struct line *ln)
{
    (void)text;
    (void)num;
    (void)ln;
    todo("tokenize() in tokens.c (36.1)");
    return -1;
}

/*
 * TODO tokens: read the next line of f with fgets into a char buf[MAX_LINE],
 * count it in *num (the caller sets *num to 0 before the first call), and
 * tokenize it into ln. Return 1 when ln holds a line, 0 at the end of the
 * file. A line that is too long, or that tokenize() refuses, has been
 * reported: skip it and read the next one. (When you skip the rest of a
 * long line, check strlen first: a piece can start with a 0 byte, and
 * then buf[strlen(buf) - 1] is outside the buffer.)
 */
int read_line(FILE *f, int *num, struct line *ln)
{
    (void)f;
    (void)num;
    (void)ln;
    todo("read_line() in tokens.c (36.1)");
    return 0;
}
