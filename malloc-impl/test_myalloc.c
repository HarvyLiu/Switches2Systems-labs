/* test_myalloc.c: the checks for checkpoints 1-3 (given). make test-tags,
   test-malloc and test-free run it on the private 1 MiB arena, built with
   AddressSanitizer and UndefinedBehaviorSanitizer:

     ./test_myalloc tags | malloc | free

   Each check prints PASS or FAIL; a checkpoint stops at its first FAIL.
   Offsets are counted from the arena's first byte (arena_lo()). */
#include "arena.h"
#include "myalloc.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* What the random requests of checkpoint 3 end with, when every rule of
   README.md is followed (the course's block model gives the same). */
#define RANDOM_HEAP 36896
#define RANDOM_SUM 10045744ULL

static const char *cp = "";
static int cpnum = 0;

#define FAIL(...)                                    \
  do {                                               \
    printf("FAIL  %s: ", cp);                        \
    printf(__VA_ARGS__);                             \
    printf(" (checkpoint %d)\n", cpnum);             \
    exit(1);                                         \
  } while (0)
#define PASS(...)          \
  do {                     \
    printf("PASS  %s: ", cp); \
    printf(__VA_ARGS__);   \
    printf("\n");          \
  } while (0)

static long off(const void *p) { return (long)((const char *)p - arena_lo()); }
static size_t heap_bytes(void) { return (size_t)(arena_hi() - arena_lo()); }
static size_t word(long at) {
  size_t w;
  memcpy(&w, arena_lo() + at, sizeof w);
  return w;
}

/* my_check must find nothing. */
static void healthy(const char *after) {
  int n = my_check();
  if (n != 0) FAIL("my_check found %d problem(s) after %s (its lines are above)", n, after);
}

/* The tag of the block whose payload is p: size and in-use bit. */
static void block_is(const char *name, const void *p, size_t size, int used, const char *why) {
  size_t tag = word(off(p) - 8);
  if (tag != (size | (size_t)used))
    FAIL("%s's header (at %ld) is 0x%zx, want 0x%zx: %s", name, off(p) - 8, tag, size | (size_t)used, why);
}

static void fresh(void) {
  arena_reset();
  if (my_init() != 0) FAIL("my_init() failed on an empty arena");
}

/* ------------------------------------------------------------------ */
/* Checkpoint 1: tags                                                  */
/* ------------------------------------------------------------------ */

static void test_tags(void) {
  struct { size_t size; int used; size_t want; } packs[] = {
      {48, 1, 0x31}, {32, 0, 0x20}, {4096, 1, 0x1001}, {16, 1, 0x11}, {0, 1, 0x1}};
  for (size_t i = 0; i < sizeof packs / sizeof packs[0]; i++) {
    size_t got = my_pack(packs[i].size, packs[i].used);
    if (got != packs[i].want)
      FAIL("my_pack(%zu, %d) is 0x%zx, want 0x%zx", packs[i].size, packs[i].used, got, packs[i].want);
  }
  PASS("my_pack(48, 1) is 0x31, my_pack(32, 0) is 0x20");

  struct { size_t tag; size_t size; int used; } reads[] = {
      {0x31, 48, 1}, {0x20, 32, 0}, {0x1001, 4096, 1}, {0x1, 0, 1}, {0x5f, 80, 1}};
  for (size_t i = 0; i < sizeof reads / sizeof reads[0]; i++) {
    _Alignas(16) char w[8];
    memcpy(w, &reads[i].tag, sizeof reads[i].tag);
    size_t s = my_size(w);
    int u = my_used(w);
    if (s != reads[i].size) FAIL("my_size of the tag 0x%zx is %zu, want %zu", reads[i].tag, s, reads[i].size);
    if (u != reads[i].used) FAIL("my_used of the tag 0x%zx is %d, want %d", reads[i].tag, u, reads[i].used);
  }
  PASS("my_size and my_used read a tag (0x31: 48, in use; 0x5f: 80, the low 4 bits are not size)");

  /* A hand-made heap piece: a 48-byte used block at 8, a 32-byte free
     block at 56, an epilogue at 88. */
  _Alignas(16) char buf[96];
  memset(buf, 0, sizeof buf);
  size_t t48 = 0x31, t32 = 0x20, end = 0x1;
  memcpy(buf + 8, &t48, 8);
  memcpy(buf + 48, &t48, 8);
  memcpy(buf + 56, &t32, 8);
  memcpy(buf + 80, &t32, 8);
  memcpy(buf + 88, &end, 8);
  struct { const char *what; char *got; char *want; } nav[] = {
      {"my_footer(the 48-byte block at 8)", my_footer(buf + 8), buf + 48},
      {"my_next(the 48-byte block at 8)", my_next(buf + 8), buf + 56},
      {"my_footer(the 32-byte block at 56)", my_footer(buf + 56), buf + 80},
      {"my_next(the 32-byte block at 56)", my_next(buf + 56), buf + 88},
      {"my_prev(the 32-byte block at 56)", my_prev(buf + 56), buf + 8},
  };
  for (size_t i = 0; i < sizeof nav / sizeof nav[0]; i++)
    if (nav[i].got != nav[i].want)
      FAIL("%s is at %td, want %td", nav[i].what, nav[i].got - buf, nav[i].want - buf);
  PASS("my_footer, my_next and my_prev find the neighbors from the tags");

  struct { size_t req; size_t want; } sizes[] = {
      {0, 32}, {1, 32}, {16, 32}, {17, 48}, {24, 48}, {32, 48}, {33, 64}, {100, 128}, {5000, 5024},
      {SIZE_MAX, 0}, {SIZE_MAX - 20, 0}};
  for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
    size_t got = my_block_size(sizes[i].req);
    if (got != sizes[i].want) FAIL("my_block_size(%zu) is %zu, want %zu", sizes[i].req, got, sizes[i].want);
  }
  PASS("my_block_size: 1 and 16 take 32 bytes, 17 takes 48, 100 takes 128; too big gives 0");

  arena_reset();
  if (my_init() != 0) FAIL("my_init() returned -1 on an empty arena, want 0");
  if (heap_bytes() != 32) FAIL("after my_init the heap is %zu bytes, want 32", heap_bytes());
  size_t want[4] = {0, 0x11, 0x11, 0x1};
  const char *names[4] = {"pad word", "prologue header", "prologue footer", "epilogue"};
  for (int i = 0; i < 4; i++)
    if (word(8 * i) != want[i]) FAIL("after my_init the %s at %d is 0x%zx, want 0x%zx", names[i], 8 * i, word(8 * i), want[i]);
  healthy("my_init");
  PASS("my_init: pad 0, prologue 0x11 0x11, epilogue 0x1: 32 bytes");
}

/* ------------------------------------------------------------------ */
/* Checkpoint 2: malloc                                                */
/* ------------------------------------------------------------------ */

static void test_malloc(void) {
  fresh();
  char *a = my_malloc(1);
  if (a == NULL) FAIL("my_malloc(1) on a fresh heap returned NULL");
  if (off(a) != 32) FAIL("the first my_malloc(1) returned offset %ld, want 32", off(a));
  if (heap_bytes() != 4128)
    FAIL("after the first my_malloc(1) the heap is %zu bytes, want 4128 (32 + 4096: it grows by max(block, 4096))", heap_bytes());
  block_is("a", a, 32, 1, "malloc(1) takes a 32-byte block");
  if (word(56) != 4064) FAIL("the rest of the new space, at 56, has the tag 0x%zx, want 0xfe0 (4064, free)", word(56));
  healthy("the first my_malloc(1)");
  PASS("the first my_malloc(1) is at 32; the heap grows to 4128 bytes; the free rest is 4064 bytes at 56");

  char *b = my_malloc(1);
  char *c = my_malloc(24);
  if (b == NULL || c == NULL) FAIL("my_malloc(1) or my_malloc(24) returned NULL with 4064 bytes free");
  if (off(b) != 64 || off(c) != 96) FAIL("my_malloc(1) then my_malloc(24) are at %ld and %ld, want 64 and 96", off(b), off(c));
  block_is("c", c, 48, 1, "malloc(24) takes a 48-byte block");
  if (heap_bytes() != 4128) FAIL("the heap grew to %zu bytes, want 4128: the free block was big enough", heap_bytes());
  memset(a, 'a', 16);
  memset(b, 'b', 16);
  memset(c, 'c', 32);
  healthy("filling three payloads");
  PASS("my_malloc(1), my_malloc(1), my_malloc(24): offsets 32, 64, 96");

  char *z = my_malloc(0);
  if (z == NULL) FAIL("my_malloc(0) returned NULL, want a 32-byte block");
  block_is("my_malloc(0)", z, 32, 1, "malloc(0) still takes the smallest block");
  healthy("my_malloc(0)");
  PASS("my_malloc(0) returns a 32-byte block");

  fresh();
  my_malloc(1);
  char *b2 = my_malloc(4030);
  if (b2 == NULL || off(b2) != 64) FAIL("my_malloc(4030) after my_malloc(1) is at %ld, want 64", b2 ? off(b2) : -1L);
  block_is("my_malloc(4030)", b2, 4064, 1, "it needs 4048 bytes; a 16-byte rest is too small to split off, so it takes all 4064");
  healthy("my_malloc(4030)");
  char *c2 = my_malloc(1);
  if (c2 == NULL || off(c2) != 4128 || heap_bytes() != 8224)
    FAIL("the next my_malloc(1) is at %ld with the heap %zu bytes, want 4128 and 8224 (nothing was free: grow by 4096)",
         c2 ? off(c2) : -1L, heap_bytes());
  healthy("growing a second time");
  PASS("a rest under 32 bytes is not split off; the next my_malloc(1) grows the heap to 8224");

  fresh();
  my_malloc(1);
  char *b3 = my_malloc(4014);
  block_is("my_malloc(4014)", b3, 4032, 1, "it needs 4032 bytes and the 32-byte rest is split off");
  char *c3 = my_malloc(1);
  if (c3 == NULL || off(c3) != 4096 || heap_bytes() != 4128)
    FAIL("the next my_malloc(1) is at %ld with the heap %zu bytes, want 4096 and 4128 (the 32-byte rest fits)",
         c3 ? off(c3) : -1L, heap_bytes());
  healthy("using a 32-byte rest");
  PASS("a 32-byte rest is split off and used by the next my_malloc(1)");

  fresh();
  my_malloc(100);
  if (heap_bytes() != 4128) FAIL("after my_malloc(100) the heap is %zu bytes, want 4128", heap_bytes());
  char *big = my_malloc(5000);
  if (big == NULL) FAIL("my_malloc(5000) returned NULL");
  if (heap_bytes() != 9152)
    FAIL("after my_malloc(5000) the heap is %zu bytes, want 9152 (it grows by the block's 5024 bytes)", heap_bytes());
  block_is("my_malloc(5000)", big, 5024, 1, "5000 + 16 rounded up to 16");
  memset(big, 0x5a, 5000);
  healthy("my_malloc(5000)");
  PASS("my_malloc(5000) grows the heap by 5024 bytes, to 9152");

  fresh();
  char *all = my_malloc(1048528);
  if (all == NULL || heap_bytes() != (1u << 20))
    FAIL("my_malloc(1048528) should take the rest of the 1 MiB arena exactly (heap %zu bytes)", heap_bytes());
  healthy("filling the arena");
  errno = 0;
  char *none = my_malloc(1);
  if (none != NULL || errno != ENOMEM) FAIL("with the arena full, my_malloc(1) gave %p and errno %d, want NULL and ENOMEM", (void *)none, errno);
  if (heap_bytes() != (1u << 20)) FAIL("a failed my_malloc changed the heap to %zu bytes", heap_bytes());
  healthy("a failed my_malloc");
  PASS("my_malloc(1048528) fills the arena; then my_malloc(1) fails with ENOMEM");

  fresh();
  errno = 0;
  if (my_malloc(2u << 20) != NULL || errno != ENOMEM) FAIL("my_malloc(2 MiB) on a 1 MiB arena: want NULL and errno ENOMEM");
  errno = 0;
  if (my_malloc(SIZE_MAX) != NULL || errno != ENOMEM) FAIL("my_malloc(SIZE_MAX): want NULL and errno ENOMEM");
  if (heap_bytes() != 32) FAIL("failed requests changed the heap to %zu bytes, want 32", heap_bytes());
  healthy("failed requests");
  PASS("too big: NULL and ENOMEM, and the heap is unchanged");

  fresh();
  char *prev = NULL;
  size_t prev_size = 0;
  for (size_t n = 1; n <= 300; n++) {
    char *p = my_malloc(n);
    if (p == NULL) FAIL("my_malloc(%zu) returned NULL (request %zu of 300)", n, n);
    if ((uintptr_t)p % 16 != 0) FAIL("my_malloc(%zu) returned a payload that is not 16-aligned", n);
    if (prev != NULL && p < prev + prev_size)
      FAIL("my_malloc(%zu) is at %ld, inside the block before it (%ld to %ld)", n, off(p), off(prev) - 8, off(prev) - 8 + (long)prev_size);
    memset(p, (int)(n & 0xff), n);
    prev = p;
    prev_size = my_block_size(n);
  }
  healthy("300 mallocs");
  PASS("300 mallocs of 1 to 300 bytes: no overlaps, 16-aligned, heap %zu bytes", heap_bytes());
}

/* ------------------------------------------------------------------ */
/* Checkpoint 3: free and coalescing                                   */
/* ------------------------------------------------------------------ */

/* a, b, c, d: four 32-byte blocks (my_malloc(16)) at 32, 64, 96, 128. */
static void four(char **a, char **b, char **c, char **d) {
  fresh();
  *a = my_malloc(16);
  *b = my_malloc(16);
  *c = my_malloc(16);
  *d = my_malloc(16);
  if (!*a || !*b || !*c || !*d || off(*a) != 32 || off(*d) != 128) FAIL("four my_malloc(16) are not at 32, 64, 96, 128");
}

static unsigned long long seed;
static unsigned rnd(unsigned n) {
  seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned)(seed >> 33) % n;
}

static void test_free(void) {
  char *a, *b, *c, *d, *p;

  four(&a, &b, &c, &d);
  my_free(NULL);
  healthy("my_free(NULL)");
  my_free(b);
  block_is("b", b, 32, 0, "case 1: both neighbors are in use, so b is free alone");
  block_is("a", a, 32, 1, "a is still in use");
  block_is("c", c, 32, 1, "c is still in use");
  healthy("case 1");
  p = my_malloc(16);
  if (p != b) FAIL("case 1: my_malloc(16) is at %ld, want b's 64", off(p));
  PASS("case 1: free b between a and c in use: b is a free 32-byte block, and my_malloc(16) gets it back");

  four(&a, &b, &c, &d);
  my_free(c);
  my_free(b);
  block_is("b", b, 64, 0, "case 2: the next block c is free, so b and c merge into 64 bytes");
  healthy("case 2");
  p = my_malloc(48);
  if (p != b) FAIL("case 2: my_malloc(48) is at %ld, want b's 64", off(p));
  PASS("case 2: free c, then b: b and c merge into one free 64-byte block at b");

  four(&a, &b, &c, &d);
  my_free(a);
  my_free(b);
  block_is("a", a, 64, 0, "case 3: the previous block a is free, so a and b merge into 64 bytes at a");
  healthy("case 3");
  p = my_malloc(48);
  if (p != a) FAIL("case 3: my_malloc(48) is at %ld, want a's 32", off(p));
  PASS("case 3: free a, then b: a and b merge into one free 64-byte block at a");

  four(&a, &b, &c, &d);
  my_free(a);
  my_free(c);
  my_free(b);
  block_is("a", a, 96, 0, "case 4: both neighbors are free, so a, b and c merge into 96 bytes at a");
  healthy("case 4");
  p = my_malloc(80);
  if (p != a) FAIL("case 4: my_malloc(80) is at %ld, want a's 32", off(p));
  PASS("case 4: free a and c, then b: a, b and c merge into one free 96-byte block at a");

  four(&a, &b, &c, &d);
  my_free(d);
  my_free(b);
  my_free(a);
  my_free(c);
  block_is("a", a, 4096, 0, "everything freed: one free block of all 4096 bytes");
  healthy("freeing everything");
  PASS("free all four: one free block of 4096 bytes at 24");

  /* First fit: the first free block that is big enough, not the best. */
  fresh();
  char *A = my_malloc(48), *X = my_malloc(16), *B = my_malloc(16), *Y = my_malloc(16);
  (void)X;
  (void)Y;
  my_free(A);
  my_free(B);
  p = my_malloc(16);
  if (p != A) FAIL("first fit: free blocks of 64 (at 24) and 32 (at 120): my_malloc(16) is at %ld, want 32 (the first that fits)", off(p));
  block_is("my_malloc(16)", p, 32, 1, "the 64-byte block is split: 32 used, 32 free");
  char *q = my_malloc(16);
  if (q != A + 32) FAIL("first fit: the next my_malloc(16) is at %ld, want 64 (the 32-byte rest comes first)", off(q));
  healthy("first fit");
  PASS("first fit: the first free block that is big enough, split if 32 bytes or more are left");

  /* Growing when the last block is free but too small. */
  fresh();
  my_malloc(100);
  char *big = my_malloc(5000);
  if (big == NULL || off(big) != 160)
    FAIL("my_malloc(5000) after my_malloc(100) is at %ld, want 160: the new space merges with the free block before it (case 3)",
         big ? off(big) : -1L);
  if (heap_bytes() != 9152) FAIL("the heap is %zu bytes, want 9152 (grow by the whole 5024, not less)", heap_bytes());
  healthy("growing next to a free block");
  my_free(big);
  if (word(152) != 8992) FAIL("after my_free(big) the block at 152 has the tag 0x%zx, want 0x2320 (8992, free)", word(152));
  healthy("freeing the big block");
  PASS("growing merges the new space with a free last block: my_malloc(5000) at 160, heap 9152");

  /* calloc */
  fresh();
  p = my_malloc(40);
  memset(p, 0xff, 40);
  my_free(p);
  unsigned char *z = my_calloc(5, 8);
  if ((char *)z != p) FAIL("my_calloc(5, 8) is at %ld, want %ld (first fit)", off(z), off(p));
  for (int i = 0; i < 40; i++)
    if (z[i] != 0) FAIL("my_calloc(5, 8): byte %d is %#x, want 0", i, z[i]);
  if (my_calloc(0, 8) == NULL) FAIL("my_calloc(0, 8) returned NULL, want a block");
  errno = 0;
  if (my_calloc(SIZE_MAX / 2, 4) != NULL || errno != ENOMEM) FAIL("my_calloc(SIZE_MAX / 2, 4) overflows: want NULL and ENOMEM");
  errno = 0;
  if (my_calloc(((size_t)1 << 61) + 1, 8) != NULL || errno != ENOMEM)
    FAIL("my_calloc(2^61 + 1, 8) overflows (the product wraps to 8): want NULL and ENOMEM");
  errno = 0;
  if (my_calloc((size_t)1 << 19, ((size_t)1 << 45) + 1) != NULL || errno != ENOMEM)
    FAIL("my_calloc(2^19, 2^45 + 1) overflows (the product wraps to 2^19, which fits): want NULL and ENOMEM");
  healthy("my_calloc");
  PASS("my_calloc zeroes the block; an overflowing count * size gives NULL and ENOMEM");

  /* realloc */
  fresh();
  p = my_realloc(NULL, 10);
  if (p == NULL || off(p) != 32) FAIL("my_realloc(NULL, 10) should act as my_malloc(10): at 32");
  strcpy(p, "123456789");
  if (my_realloc(p, 16) != p) FAIL("my_realloc(p, 16) moved: 16 bytes fit p's 32-byte block");
  if (my_realloc(p, 1) != p) FAIL("my_realloc(p, 1) moved: a smaller size stays in place");
  block_is("p", p, 32, 1, "a shrink changes nothing");
  char *w = my_malloc(100);
  if (my_realloc(w, 10) != w) FAIL("my_realloc(w, 10) moved: a smaller size stays in place");
  block_is("w", w, 128, 1, "my_realloc(w, 10) on a 128-byte block changes nothing: no split");
  my_free(w);
  b = my_malloc(16);
  c = my_malloc(16);
  my_free(b);
  char *r = my_realloc(p, 40);
  if (r == NULL || off(r) != 128)
    FAIL("my_realloc(p, 40) is at %ld, want 128: malloc the new block first (first fit), copy, then free p", r ? off(r) : -1L);
  if (strcmp(r, "123456789") != 0) FAIL("my_realloc did not keep the bytes");
  block_is("the old p", p, 64, 0, "the old block is freed and merges with b's free block");
  healthy("my_realloc that moves");
  errno = 0;
  if (my_realloc(r, 2u << 20) != NULL || errno != ENOMEM) FAIL("my_realloc(r, 2 MiB): want NULL and ENOMEM");
  if (strcmp(r, "123456789") != 0) FAIL("a failed my_realloc changed the old block's bytes");
  block_is("r", r, 64, 1, "a failed my_realloc leaves the old block in use");
  errno = 0;
  if (my_realloc(r, SIZE_MAX) != NULL || errno != ENOMEM) FAIL("my_realloc(r, SIZE_MAX): want NULL and ENOMEM");
  healthy("a failed my_realloc");
  if (my_realloc(r, 0) != NULL) FAIL("my_realloc(r, 0) should free r and return NULL");
  if (word(off(r) - 8) & 1) FAIL("my_realloc(r, 0) returned NULL but r's block is still in use");
  healthy("my_realloc(r, 0)");
  (void)c;
  PASS("my_realloc: NULL acts as malloc, shrinking stays, growing moves (malloc, copy, free), 0 frees");

  /* free keeps errno (glibc asks that of a free that replaces its own). */
  fresh();
  p = my_malloc(16);
  errno = EINTR;
  my_free(p);
  if (errno != EINTR) FAIL("my_free changed errno from EINTR to %d", errno);
  PASS("my_free leaves errno alone");

  /* Random requests: the same rules give the same blocks. */
  fresh();
  enum { SLOTS = 64, OPS = 4000 };
  unsigned char *ptr[SLOTS] = {0};
  size_t len[SLOTS] = {0};
  unsigned long long sum = 0;
  seed = 41;
  for (int i = 0; i < OPS; i++) {
    int k = (int)rnd(SLOTS);
    if (ptr[k] == NULL) {
      len[k] = 1 + rnd(rnd(4) == 0 ? 3000 : 100);
      ptr[k] = my_malloc(len[k]);
      if (ptr[k] == NULL) FAIL("random request %d: my_malloc(%zu) returned NULL", i, len[k]);
      if ((uintptr_t)ptr[k] % 16) FAIL("random request %d: my_malloc(%zu) is not 16-aligned", i, len[k]);
      memset(ptr[k], k, len[k]);
      sum += (unsigned long long)off(ptr[k]);
    } else {
      for (size_t j = 0; j < len[k]; j++)
        if (ptr[k][j] != (unsigned char)k) FAIL("random request %d: a payload's bytes changed while it was in use", i);
      if (rnd(4) == 0) {
        size_t n = 1 + rnd(rnd(4) == 0 ? 3000 : 100);
        unsigned char *np = my_realloc(ptr[k], n);
        if (np == NULL) FAIL("random request %d: my_realloc(%zu) returned NULL", i, n);
        size_t keep = n < len[k] ? n : len[k];
        for (size_t j = 0; j < keep; j++)
          if (np[j] != (unsigned char)k) FAIL("random request %d: my_realloc did not keep the bytes", i);
        memset(np, k, n);
        ptr[k] = np;
        len[k] = n;
        sum += (unsigned long long)off(np);
      } else {
        my_free(ptr[k]);
        ptr[k] = NULL;
      }
    }
    if (my_check() != 0) FAIL("my_check found problems after random request %d (its lines are above)", i);
  }
  size_t end = heap_bytes();
  if (end != RANDOM_HEAP || sum != RANDOM_SUM)
    FAIL("after %d random requests the heap is %zu bytes and the offsets add up to %llu; want %d and %llu: "
         "every rule in README.md gives exactly these (first fit, the split rule, growth)",
         OPS, end, sum, RANDOM_HEAP, RANDOM_SUM);
  for (int k = 0; k < SLOTS; k++) my_free(ptr[k]);
  healthy("freeing every random block");
  if (word(24) != (end - 32)) FAIL("after freeing everything the block at 24 has the tag 0x%zx, want one free block of %zu", word(24), end - 32);
  PASS("%d random requests: my_check after each, the same blocks as the rules give", OPS);
}

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  const char *which = argc > 1 ? argv[1] : "";
  if (strcmp(which, "tags") == 0) {
    cp = "tags", cpnum = 1;
    test_tags();
  } else if (strcmp(which, "malloc") == 0) {
    cp = "malloc", cpnum = 2;
    test_malloc();
  } else if (strcmp(which, "free") == 0) {
    cp = "free", cpnum = 3;
    test_free();
  } else {
    fprintf(stderr, "usage: %s tags | malloc | free\n", argv[0]);
    return 2;
  }
  return 0;
}
