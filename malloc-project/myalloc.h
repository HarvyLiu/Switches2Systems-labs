/* myalloc.h: your allocator (given: do not change it). The same names as
   labs/malloc-impl's myalloc.h, plus my_check_list, which you write in
   this project. README.md describes the free-list layout the tests use. */
#ifndef MYALLOC_H
#define MYALLOC_H
#include <stddef.h>

/* ---- From 41.2 (your myalloc.c, copied in) ---- */
size_t my_pack(size_t size, int used);
size_t my_size(const char *tag);
int my_used(const char *tag);
char *my_footer(char *hdr);
char *my_next(char *hdr);
char *my_prev(char *hdr);
size_t my_block_size(size_t request);
int my_init(void);  /* the driver calls it after every arena_reset() */
void *my_malloc(size_t size);
void my_free(void *p);
void *my_calloc(size_t count, size_t size);
void *my_realloc(void *p, size_t size);

/* ---- New in this project (in your myalloc.c) ----
   Walks your free list and checks it against the blocks (README.md, "The
   list check"). Prints one line per problem to stderr and returns how many
   it found: 0 means the list is healthy. It must return even when the
   list has a cycle. */
int my_check_list(void);

/* ---- check.c (given) ---- */
/* Walks the heap from the arena's first byte, reading the tags directly;
   if the tags are healthy, it then calls my_check_list. Prints one line
   per problem to stderr and returns how many it found: 0 means healthy. */
int my_check(void);
/* Prints one line per block to stdout: offset of its header from the
   arena's first byte, size, used or free. */
void my_dump(void);

#endif
