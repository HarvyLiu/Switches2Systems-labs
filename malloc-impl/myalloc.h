/* myalloc.h: your allocator (given: do not change it; the tests and
   check.c use exactly these names). README.md describes the block format
   and every rule the tests check. */
#ifndef MYALLOC_H
#define MYALLOC_H
#include <stddef.h>

/* ---- Checkpoint 1: tags (in myalloc.c) ----
   A tag is one 8-byte word (a size_t): the block size, a multiple of 16,
   with bit 0 set while the block is in use. "hdr" is the address of a
   block's header; "tag" is the address of any header or footer. */
size_t my_pack(size_t size, int used); /* the tag: size | used */
size_t my_size(const char *tag);       /* the size in the tag at this address
                                          (the tag with its low 4 bits cleared) */
int my_used(const char *tag);          /* its bit 0: 1 in use, 0 free */
char *my_footer(char *hdr);            /* the block's footer */
char *my_next(char *hdr);              /* the next block's header */
char *my_prev(char *hdr);              /* the previous block's header (read
                                          from its footer, just before hdr) */
size_t my_block_size(size_t request);  /* the block size malloc(request)
                                          takes; 0 if it would overflow */
int my_init(void);                     /* start an empty heap in the arena:
                                          0, or -1 when there is no room */

/* ---- Checkpoints 2 and 3 (in myalloc.c) ---- */
void *my_malloc(size_t size);
void my_free(void *p);
void *my_calloc(size_t count, size_t size);
void *my_realloc(void *p, size_t size);

/* ---- check.c (given) ---- */
/* Walks the heap from the arena's first byte, reading the tags directly
   (not through your functions). Prints one line per problem to stderr and
   returns how many it found: 0 means healthy. */
int my_check(void);
/* Prints one line per block to stdout: offset of its header from the
   arena's first byte, size, used or free. */
void my_dump(void);

#endif
