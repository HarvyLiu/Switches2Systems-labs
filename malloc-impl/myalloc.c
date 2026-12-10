/* myalloc.c: your allocator, an implicit free list with boundary tags.
   README.md gives the block format and every rule the tests check; write
   each function in the order of the checkpoints:

     make test-tags     checkpoint 1: my_pack ... my_block_size, my_init
     make test-malloc   checkpoint 2: find_fit, place, extend, my_malloc
     make test-free     checkpoint 3: coalesce, my_free, my_calloc, my_realloc

   Every function below compiles and returns a dummy value, so the tests
   build from the start. Keep the names and signatures of myalloc.h; the
   static helpers are a suggestion. */
#include "myalloc.h"
#include "arena.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>

#define WORD 8         /* bytes in a header or a footer */
#define ALIGN 16       /* payloads start at multiples of 16 */
#define MIN_BLOCK 32   /* header + 16 payload bytes + footer */
#define GROW 4096      /* the heap grows by at least this much */

static char *heap = NULL; /* set by my_init; NULL before it has run */

/* ---- Checkpoint 1: tags ---- */

size_t my_pack(size_t size, int used) {
  (void)size, (void)used;
  return 0; /* TODO tags */
}

size_t my_size(const char *tag) {
  (void)tag;
  return 0; /* TODO tags */
}

int my_used(const char *tag) {
  (void)tag;
  return 0; /* TODO tags */
}

char *my_footer(char *hdr) {
  return hdr; /* TODO tags */
}

char *my_next(char *hdr) {
  return hdr; /* TODO tags */
}

char *my_prev(char *hdr) {
  return hdr; /* TODO tags */
}

size_t my_block_size(size_t request) {
  (void)request;
  return 0; /* TODO tags */
}

int my_init(void) {
  (void)heap;
  return -1; /* TODO tags: pad, prologue, epilogue (README.md) */
}

/* ---- Checkpoint 3: coalescing (extend uses it too) ---- */

/* hdr is a block just marked free. Merge it with a free neighbor on
   either side (the four cases); return the header of the merged block. */
static char *coalesce(char *hdr) {
  return hdr; /* TODO free: until then, nothing merges */
}

/* ---- Checkpoint 2: malloc ---- */

/* Grow the heap by bytes (a multiple of 16), as README.md says; return
   the header of the new free block, or NULL when the arena is full. */
static char *extend(size_t bytes) {
  (void)bytes;
  (void)coalesce;
  return NULL; /* TODO malloc */
}

/* First fit: the first free block of at least need bytes, or NULL. */
static char *find_fit(size_t need) {
  (void)need;
  return NULL; /* TODO malloc */
}

/* Mark need bytes of the free block at hdr in use; split off the rest
   when it is 32 bytes or more. */
static void place(char *hdr, size_t need) {
  (void)hdr, (void)need; /* TODO malloc */
}

void *my_malloc(size_t size) {
  (void)size;
  (void)extend, (void)find_fit, (void)place;
  return NULL; /* TODO malloc */
}

/* ---- Checkpoint 3: free, calloc, realloc ---- */

void my_free(void *p) {
  (void)p; /* TODO free */
}

void *my_calloc(size_t count, size_t size) {
  (void)count, (void)size;
  return NULL; /* TODO free */
}

void *my_realloc(void *p, size_t size) {
  (void)p, (void)size;
  return NULL; /* TODO free */
}
