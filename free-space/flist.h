/* flist.h: a free list kept inside the free space (Part 41, free-space).
 *
 * The allocator manages one region of bytes that you hand it with fl_init.
 * Every byte of the region is in exactly one chunk:
 *
 *   a free chunk starts with a node_t: its size and the next free chunk;
 *   a handed-out chunk starts with a header_t: its size and FL_MAGIC, and
 *   the bytes after the header are the payload fl_alloc returns.
 *
 * A chunk's size counts the whole chunk, header or node included. Sizes
 * are multiples of 16, so every payload stays 16-aligned, as malloc's do
 * on 64-bit Linux. The free list is kept in address order. */
#ifndef FLIST_H
#define FLIST_H

#include <stddef.h>

typedef struct node_t {
    size_t size;            /* bytes in this free chunk, node included */
    struct node_t *next;    /* the next free chunk, higher in memory, or NULL */
} node_t;                   /* 16 bytes on 64-bit Linux */

typedef struct {
    size_t size;            /* bytes in this chunk, header included */
    size_t magic;           /* FL_MAGIC while the chunk is handed out */
} header_t;                 /* 16 bytes */

#define FL_MAGIC 0x5eed5eedu

/* The smallest chunk the list keeps: a header and 16 bytes of payload. A
 * split whose rest would be smaller hands out the whole chunk instead. */
#define FL_MIN_CHUNK 32

enum fl_policy { FL_FIRST, FL_BEST };

/* Manage heap[0 .. size-1] as one free chunk. heap must be 16-aligned and
 * size a multiple of 16, at least FL_MIN_CHUNK. coalesce: 1 to merge a freed
 * chunk with free neighbors, 0 not to. */
void fl_init(void *heap, size_t size, enum fl_policy policy, int coalesce);

/* A 16-aligned pointer to n bytes, or NULL if no free chunk is big enough.
 * fl_alloc(0) returns NULL, as the course's own malloc does. */
void *fl_alloc(size_t n);

/* Give back a pointer fl_alloc returned. fl_free(NULL) does nothing. */
void fl_free(void *p);

/* The first free chunk (lowest address), or NULL: the tests walk the list. */
node_t *fl_head(void);

/* Prints the free list as "[offset:size offset:size ...]", offsets from
 * the start of the region. */
void fl_print(void);

#endif
