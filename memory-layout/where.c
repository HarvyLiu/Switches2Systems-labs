/* where.c: print one address from each part of a running program.
 *
 * Build and run it twice:  make where  &&  ./where  &&  ./where
 * The addresses move from run to run. Their order does not. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int score = 5;      /* a global with a starting value */
int total;          /* a global with no starting value */

int main(void) {
    int local = 1;                  /* a local variable */
    static int kept = 2;            /* a local with static storage duration */
    const char *name = "Harvy";     /* the pointer is a local; the text is not */
    int *block = malloc(4);         /* memory from the heap */
    if (block == NULL) return 1;

    uintptr_t code = (uintptr_t)main;
    uintptr_t literal = (uintptr_t)name;
    uintptr_t data = (uintptr_t)&score;
    uintptr_t bss = (uintptr_t)&total;
    uintptr_t heap = (uintptr_t)block;
    uintptr_t stack = (uintptr_t)&local;

    printf("code    main       %p\n", (void *)code);
    printf("literal \"Harvy\"    %p\n", (void *)literal);
    printf("data    score      %p\n", (void *)data);
    printf("data    total      %p\n", (void *)bss);
    printf("data    kept       %p\n", (void *)&kept);
    printf("heap    block      %p\n", (void *)heap);
    printf("stack   local      %p\n", (void *)stack);

    int ok = code < literal && literal < data && data < heap && heap < stack;
    printf("code < literal < data < heap < stack: %s\n", ok ? "yes" : "no");
    free(block);
    return 0;
}
