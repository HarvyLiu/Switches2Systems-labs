/* check.c: the heap checker (given; a course file: labs/malloc-impl's
   check.c with one change, the call to your my_check_list at the end). It
   reads the block format of README.md directly from the arena, so it does
   not trust your helper functions:

     start = arena_lo() rounded up to a multiple of 16
     start +  0   pad word, 0
     start +  8   prologue header 16|1
     start + 16   prologue footer 16|1
     start + 24   the first block's header (its payload at start + 32)
     ...          blocks, each [header][payload][footer], header == footer
     hi - 8       epilogue header 0|1, where hi = arena_hi()

   my_check also finds: a size that is not a multiple of 16 or below 32,
   bits 1-3 of a tag not 0, a block that runs past the epilogue, two free
   blocks side by side (coalescing missed), a payload not 16-aligned. It
   never reads outside [start, hi), whatever the tags say.

   Only when all of that is healthy does my_check call your my_check_list
   (the free list), so your list check may trust the tags. */
#include "arena.h"
#include "myalloc.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static size_t word_at(const char *p) {
  size_t w;
  memcpy(&w, p, sizeof w);
  return w;
}

/* The heap's first byte and length; 0 when there is no heap yet. */
static size_t heap_bounds(char **start) {
  char *lo = arena_lo(), *hi = arena_hi();
  if (lo == NULL || hi == NULL || hi < lo) return 0;
  size_t pad = (16 - (uintptr_t)lo % 16) % 16;
  if ((size_t)(hi - lo) < pad) return 0;
  *start = lo + pad;
  return (size_t)(hi - lo) - pad;
}

int my_check(void) {
  char *start;
  size_t len = heap_bounds(&start);
  if (len == 0) return 0; /* nothing in the arena yet */
  int bad = 0;
  if (len < 32 || len % 8 != 0) {
    fprintf(stderr, "my_check: the heap is %zu bytes: want at least 32, a multiple of 8\n", len);
    return 1;
  }
  if (word_at(start) != 0) { fprintf(stderr, "my_check: pad word at 0 is 0x%zx, want 0\n", word_at(start)); bad++; }
  if (word_at(start + 8) != 0x11) { fprintf(stderr, "my_check: prologue header at 8 is 0x%zx, want 0x11\n", word_at(start + 8)); bad++; }
  if (word_at(start + 16) != 0x11) { fprintf(stderr, "my_check: prologue footer at 16 is 0x%zx, want 0x11\n", word_at(start + 16)); bad++; }

  size_t off = 24; /* offsets from start; off + 8 <= len below */
  int prev_free = 0;
  for (;;) {
    if (len - off < 8) { fprintf(stderr, "my_check: no epilogue: the walk passed the end of the heap\n"); return bad + 1; }
    size_t tag = word_at(start + off);
    size_t size = tag & ~(size_t)15;
    if (tag & 0xe) { fprintf(stderr, "my_check: block at %zu: tag 0x%zx has bits 1-3 set\n", off, tag); return bad + 1; }
    if (size == 0) break; /* the epilogue */
    if (size < 32) { fprintf(stderr, "my_check: block at %zu: size %zu is below 32\n", off, size); return bad + 1; }
    if (size > len - 8 - off) { fprintf(stderr, "my_check: block at %zu: size %zu runs past the epilogue\n", off, size); return bad + 1; }
    if ((uintptr_t)(start + off + 8) % 16 != 0) { fprintf(stderr, "my_check: block at %zu: payload not 16-aligned\n", off); bad++; }
    size_t foot = word_at(start + off + size - 8);
    if (foot != tag) { fprintf(stderr, "my_check: block at %zu: header 0x%zx, footer 0x%zx\n", off, tag, foot); bad++; }
    int is_free = !(tag & 1);
    if (is_free && prev_free) { fprintf(stderr, "my_check: block at %zu: two free blocks side by side\n", off); bad++; }
    prev_free = is_free;
    off += size;
  }
  if (off != len - 8) { fprintf(stderr, "my_check: epilogue at %zu, but the heap ends at %zu\n", off, len); bad++; }
  else if (word_at(start + off) != 1) { fprintf(stderr, "my_check: epilogue at %zu is 0x%zx, want 0x1\n", off, word_at(start + off)); bad++; }
  if (bad) return bad;
  return my_check_list(); /* yours: the free list */
}

void my_dump(void) {
  char *start;
  size_t len = heap_bounds(&start);
  printf("heap: %zu bytes\n", len);
  if (len < 32) return;
  for (size_t off = 24; len - off >= 8;) {
    size_t tag = word_at(start + off);
    size_t size = tag & ~(size_t)15;
    if (size == 0) { printf("  %6zu  epilogue\n", off); return; }
    printf("  %6zu %6zu  %s\n", off, size, (tag & 1) ? "used" : "free");
    if (size < 32 || size > len - 8 - off) { printf("  (bad size: stop)\n"); return; }
    off += size;
  }
}
