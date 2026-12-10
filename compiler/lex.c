/*
 * lex.c: the lexer. It turns the source text into a linked list of
 * tokens (Token, in cc.h), and stops with error_at for anything that is
 * not a token.
 *
 * Every TODO names the checkpoint it belongs to, so grep for "TODO" and a
 * checkpoint's name to list one chapter's work. README.md says what each
 * token is.
 */
#include <string.h>

#include "cc.h"
#include "util.h"

/* Character tests by hand: no <ctype.h>. */
static int is_digit(char c) { return c >= '0' && c <= '9'; }
static int is_letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

/* A new token on the heap, all zero but its kind and line. */
static Token *new_token(TokenKind kind, int line)
{
    Token *t = xcalloc(1, sizeof *t);
    t->kind = kind;
    t->line = line;
    return t;
}

Token *lex(const char *p)
{
    Token head = {0};      /* a dummy first token: the real list is head.next */
    Token *last = &head;   /* append with  last = last->next = t; */
    int line = 1;

    while (*p) {
        /*
         * TODO return: skip white space (space, tab, '\r', newline, and
         * C's rarer '\f' and '\v'); count
         * each '\n' in line. Skip comments: // to the end of the line (or
         * of the file: the last line may have no newline), and
         * from slash-star to the next star-slash (count the newlines in
         * it; one that never ends is an error, reported on the line where
         * it starts).
         */

        /*
         * TODO return: a number. Read the digits with the digit loop
         * (value = value * 10 + digit), keep its text in t->text and its
         * value in t->value (int64_t). A letter or _ right after the digits
         * is an error (1x). A value above 2147483647 is an error too:
         * s2cc's numbers are int. Check it after each digit, so that a
         * number of 30 digits never overflows value. A number has no
         * sign (-5 is the tokens - and 5) and is always decimal (010 is
         * ten). Leading zeros may be any number of digits (70 zeros then
         * 7 is 7): text is a char[64], so keep only its first 63 digits
         * (cut the rest off; it is not an error).
         */

        /*
         * TODO return: a name or a keyword. Read the whole word (letters,
         * digits, _), then compare it with the keywords: int, void, return.
         * A name of 63 characters is fine; 64 or more is an error (text
         * is a char[64]).
         */

        /*
         * TODO return: the punctuation ( ) { } ;  (TK_PUNCT, text as
         * written).
         * TODO unary: - ~ !  and also -- as a token of its own, which no
         * rule uses: then --2 is refused, as C refuses it.
         * TODO binary: + * / % < >  and <= >= == != (and ++, like --).
         * Try the two-character tokens before the one-character ones.
         * TODO locals: =
         * TODO if: && ||  and the keywords if, else
         * TODO loops: the keywords while, for, break, continue
         * TODO functions: ,
         */

        error_at(line, "unexpected character '%c'", *p);
    }

    Token *end = new_token(TK_EOF, line);
    strcpy(end->text, "end of file");
    last->next = end;
    /* TODO return: delete the next two lines once you use the helpers.
     * They are here only so that the starter builds with no warning that
     * is_digit and is_letter are unused. */
    (void)is_digit;
    (void)is_letter;
    return head.next;
}
