/* flist.c: your free-list allocator (Part 41, free-space).
 *
 * fl_init, fl_head and fl_print are given. You write fl_alloc and fl_free,
 * one checkpoint at a time:
 *
 *   1. make test-split  fl_alloc: first fit, splitting the chunk it takes
 *   2. make test-free   fl_free: the magic check, then back into the list
 *                       in address order
 *   3. make test-merge  fl_free: coalescing with the free neighbors
 *   4. make test-best   fl_alloc: best fit when the policy is FL_BEST
 *
 * The rules are in flist.h and in the chapter. */
#include "flist.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static char *base;              /* the region's first byte */
static size_t heap_size;        /* bytes in the region */
static node_t *head;            /* the first free chunk, or NULL */
static enum fl_policy policy;   /* FL_FIRST or FL_BEST */
static int merge;               /* 1: coalesce in fl_free */

void fl_init(void *heap, size_t size, enum fl_policy pol, int coalesce) {
    base = heap;
    heap_size = size;
    policy = pol;
    merge = coalesce;
    head = (node_t *)base;      /* the whole region is one free chunk */
    head->size = size;
    head->next = NULL;
}

node_t *fl_head(void) {
    return head;
}

void fl_print(void) {
    printf("[");
    for (node_t *c = head; c != NULL; c = c->next) {
        printf("%s%td:%zu", c == head ? "" : " ", (char *)c - base, c->size);
    }
    printf("]\n");
}

void *fl_alloc(size_t n) {
    /* TODO (checkpoint 1): find a free chunk with room for a header and n
     * bytes rounded up to 16, split it, write the header, return the
     * payload. (checkpoint 4: best fit.) */
    (void)n;
    return NULL;
}

void fl_free(void *p) {
    /* TODO (checkpoint 2): find p's header, check its magic with assert,
     * and put the chunk back into the list in address order.
     * (checkpoint 3: coalescing.) */
    (void)p;
}
