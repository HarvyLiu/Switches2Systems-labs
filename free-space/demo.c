/* demo.c: runs your flist.c and prints the free list after every step.
 *
 *   ./demo                 three fl_alloc(100), free the middle, the first
 *                          and the last, then fl_alloc(300); first fit
 *   ./demo merge           the same, with coalescing
 *   ./demo first N...      start from the free chunks 0:320 and 400:240 in
 *                          a 720-byte region, then fl_alloc(N) for each N;
 *                          first fit, no coalescing
 *   ./demo best N...       the same under best fit
 *
 * Offsets are counted from the start of the region. */
#include "flist.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The region: 4 KiB, 16-aligned like a block from malloc. */
static _Alignas(16) unsigned char heap[4096];

static void show(const char *what, void *p) {
    if (p == NULL) printf("%-18s -> NULL  ", what);
    else printf("%-18s -> %-4ld  ", what, (long)((unsigned char *)p - heap));
    fl_print();
}

static void figures(int coalesce) {
    fl_init(heap, sizeof heap, FL_FIRST, coalesce);
    printf("%-28s", "start");
    fl_print();
    void *a = fl_alloc(100);
    show("a = fl_alloc(100)", a);
    void *b = fl_alloc(100);
    show("b = fl_alloc(100)", b);
    void *c = fl_alloc(100);
    show("c = fl_alloc(100)", c);
    fl_free(b);
    printf("%-28s", "fl_free(b)");
    fl_print();
    fl_free(a);
    printf("%-28s", "fl_free(a)");
    fl_print();
    fl_free(c);
    printf("%-28s", "fl_free(c)");
    fl_print();
    show("d = fl_alloc(300)", fl_alloc(300));
}

static void requests(enum fl_policy pol, int argc, char **argv) {
    fl_init(heap, 720, pol, 0);
    void *p0 = fl_alloc(304);
    fl_alloc(64);
    void *p2 = fl_alloc(224);
    fl_alloc(64);
    fl_free(p0);
    fl_free(p2);
    printf("%-28s", pol == FL_BEST ? "best fit, start" : "first fit, start");
    fl_print();
    for (int i = 0; i < argc; i++) {
        char what[32];
        snprintf(what, sizeof what, "fl_alloc(%s)", argv[i]);
        show(what, fl_alloc((size_t)strtoul(argv[i], NULL, 10)));
    }
}

int main(int argc, char **argv) {
    if (argc == 1) figures(0);
    else if (argc == 2 && strcmp(argv[1], "merge") == 0) figures(1);
    else if (strcmp(argv[1], "first") == 0) requests(FL_FIRST, argc - 2, argv + 2);
    else if (strcmp(argv[1], "best") == 0) requests(FL_BEST, argc - 2, argv + 2);
    else {
        fprintf(stderr, "usage: %s [merge] | %s first|best N...\n", argv[0], argv[0]);
        return 2;
    }
    return 0;
}
