/*
 * walk_main.c: the command line of s2walk, the tree-walk interpreter
 * (given).
 *
 *   ./s2walk FILE.c       run FILE.c's main straight from the tree
 *   ./s2walk -s FILE.c    the same, then print "visits: N" on stderr: how
 *                         many nodes eval and exec visited
 *
 * The exit status is the low 8 bits of main's result, as on the course
 * machine; 1 for an error in the C source (your front end prints
 * "FILE:LINE: error: ..."); 2 for a wrong command line or a file that
 * cannot be read; 3 when the program cannot go on (walk.c says why).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cc.h"
#include "util.h"
#include "vm.h"

int main(int argc, char **argv)
{
    int stats = 0, bad = 0;
    const char *in = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0 && !stats)
            stats = 1;
        else if (!in && argv[i][0] != '-')
            in = argv[i];
        else
            bad = 1;
    }
    if (!in || bad) {
        fprintf(stderr, "usage: s2walk [-s] FILE.c\n");
        return 2;
    }
    src_name = in;
    Node *program = parse(lex(read_file(in)));
    resolve(program);

    int has_main = 0;
    for (Node *fn = program; fn; fn = fn->next)
        if (fn->body && strcmp(fn->name, "main") == 0)
            has_main = 1;
    if (!has_main) {
        fprintf(stderr, "%s: no main to run\n", in);
        return 3;
    }

    int32_t result = walk(program);
    fflush(stdout);   /* the program's output first, then the count */
    if (stats)
        fprintf(stderr, "visits: %lld\n", walk_visits);
    /* The low 8 bits, as the course machine's exit device keeps them
       (Part 17). Linux keeps only the low 8 bits of an exit status too, so
       returning the whole result would give the same status: no test can
       tell the two apart. The mask says what the machine does. */
    return (int)((uint32_t)result & 0xff);
}
