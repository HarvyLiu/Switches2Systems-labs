/*
 * vm_main.c: the command line of s2vm, the bytecode VM (given).
 *
 *   ./s2vm FILE.c      compile FILE.c to bytecode (compile.c) and run main
 *   ./s2vm FILE.bc     read hand-written bytecode (bcload.c) and run main
 *   ./s2vm -d FILE     print the bytecode of every function (debug.c);
 *                      do not run it
 *   ./s2vm -T FILE     run it, printing the stack and each instruction
 *                      before the VM runs it (the trace, on stdout)
 *   ./s2vm -c FILE     run it, then print "dispatches: N" on stderr: how
 *                      many instructions the VM ran
 *
 * The exit status is the low 8 bits of main's result, as on the course
 * machine; 1 for an error in the source (your front end, your compile.c
 * or bcload.c print "FILE:LINE: error: ..."); 2 for a wrong command line
 * or a file that cannot be read; 3 when the program cannot go on (vm.c
 * says why).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cc.h"
#include "util.h"
#include "vm.h"

void vm_trace(const Program *p, const Function *fn, int depth, const uint8_t *ip,
              const int32_t *stack, const int32_t *sp)
{
    static const Function *last_fn;
    static int last_depth = -1;
    if (fn != last_fn || depth != last_depth) {   /* main at the start, then every call and return */
        printf("-- %s --\n", fn->name);
        last_fn = fn;
        last_depth = depth;
    }
    printf("          [");
    for (const int32_t *v = stack; v < sp; v++)
        printf(v == stack ? "%d" : " %d", *v);
    printf("]\n");
    disassemble_instruction(p, &fn->chunk, (int)(ip - fn->chunk.code));
}

static int ends_with(const char *s, const char *end)
{
    size_t n = strlen(s), m = strlen(end);
    return n >= m && strcmp(s + n - m, end) == 0;
}

int main(int argc, char **argv)
{
    int dis = 0, trace = 0, count = 0, bad = 0;
    const char *in = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0 && !dis)
            dis = 1;
        else if (strcmp(argv[i], "-T") == 0 && !trace)
            trace = 1;
        else if (strcmp(argv[i], "-c") == 0 && !count)
            count = 1;
        else if (!in && argv[i][0] != '-')
            in = argv[i];
        else
            bad = 1;
    }
    if (!in || bad || dis + trace + count > 1) {
        fprintf(stderr, "usage: s2vm [-d | -T | -c] FILE.c\n"
                        "       s2vm [-d | -T | -c] FILE.bc\n");
        return 2;
    }
    src_name = in;
    static Program p;
    if (ends_with(in, ".bc")) {
        bc_load(in, &p);
    } else {
        Node *tree = parse(lex(read_file(in)));
        resolve(tree);
        compile(tree, &p);
    }
    link_natives(&p);

    if (dis) {
        for (int i = 0; i < p.count; i++)
            if (p.items[i].chunk.count > 0)
                disassemble_function(&p, &p.items[i]);
        return 0;
    }
    int m = find_function(&p, "main");
    if (m < 0 || p.items[m].chunk.count == 0) {
        fprintf(stderr, "%s: no main to run\n", in);
        return 3;
    }
    int32_t result = vm_run(&p, m, trace);
    fflush(stdout);   /* the program's output first, then the count */
    if (count)
        fprintf(stderr, "dispatches: %lld\n", vm_dispatches);
    /* The low 8 bits, as the course machine's exit device keeps them. */
    return (int)((uint32_t)result & 0xff);
}
