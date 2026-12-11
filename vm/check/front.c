/*
 * front.c: the checker's probe of your Part 37 front end (given). It
 * reads FILE.c with lex, parse and resolve, and exits 0 if they accept
 * it; your front end's error_at prints the message and exits 1 if not.
 * The checker runs it on every program before the checkpoints, so that a
 * bug in ../compiler is reported as one, not as a bug in this folder.
 */
#include <stdio.h>

#include "cc.h"
#include "util.h"

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: build/front FILE.c\n");
        return 2;
    }
    src_name = argv[1];
    resolve(parse(lex(read_file(argv[1]))));
    return 0;
}
