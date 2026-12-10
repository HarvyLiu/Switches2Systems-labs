/* gen.c: writes the course's own allocator traces (given; written for this
 * course). make runs it once:
 *   ./gen DIR     writes DIR/random-small.trace, random-large, stripes,
 *                 grow and full with fixed seeds,
 * so every machine gets the same files. The random numbers come from a
 * 32-bit xorshift: three shifts and three XORs per number (next() below). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t x;
static uint32_t next(void) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
static uint32_t rnd(uint32_t n) { return next() % n; }

static FILE *out;
static long live[100000], nlive, next_id;
static size_t sizes[200000];

static void open_trace(const char *dir, const char *name, const char *what, uint32_t seed) {
  char path[512];
  snprintf(path, sizeof path, "%s/%s.trace", dir, name);
  if (!(out = fopen(path, "w"))) { perror(path); exit(1); }
  fprintf(out, "# %s.trace: %s\n# made by gen.c, seed %u\n", name, what, seed);
  x = seed; nlive = 0; next_id = 0;
}
static long do_alloc(size_t s) { long id = next_id++; fprintf(out, "alloc %ld %zu\n", id, s); sizes[id] = s; live[nlive++] = id; return id; }
static void do_free_at(long k) { fprintf(out, "free %ld\n", live[k]); live[k] = live[--nlive]; }
static void free_all(void) { while (nlive) do_free_at(nlive - 1); fclose(out); }

static size_t small_size(void) { return 1 + rnd(128); }
static size_t mixed_size(void) {
  uint32_t r = rnd(100);
  if (r < 80) return 1 + rnd(64);
  if (r < 95) return 65 + rnd(448);
  return 513 + rnd(7680);
}

static void random_trace(const char *dir, const char *name, const char *what, uint32_t seed,
                         long nreq, long target, size_t (*size)(void), uint32_t realloc_pct) {
  open_trace(dir, name, what, seed);
  for (long k = 0; k < nreq; k++) {
    if (nlive > 0 && rnd(100) < realloc_pct) {
      long id = live[rnd(nlive)];
      size_t s = size();
      fprintf(out, "realloc %ld %zu\n", id, s);
      sizes[id] = s;
    } else if (nlive == 0 || (long)rnd(2 * target) >= nlive) do_alloc(size());
    else do_free_at(rnd(nlive));
  }
  free_all();
}

int main(int argc, char **argv) {
  if (argc != 2) { fprintf(stderr, "usage: ./gen DIR\n"); return 2; }
  const char *d = argv[1];

  random_trace(d, "random-small", "400 random requests, sizes 1-128, about 20 live", 41, 400, 20, small_size, 0);
  random_trace(d, "random-large", "20000 random requests, mixed sizes 1-8192, about 1500 live, 5% realloc", 7, 20000, 1500, mixed_size, 5);

  /* stripes: small and large blocks in turn; free the small ones; then ask
   * for blocks too big for the holes they left. */
  open_trace(d, "stripes", "1000 small/large pairs, free the small ones, then 1000 mid-size", 0);
  for (int k = 0; k < 1000; k++) { do_alloc(16); do_alloc(112); }
  for (long k = nlive - 2; k >= 0; k -= 2) do_free_at(k);
  for (int k = 0; k < 1000; k++) do_alloc(64);
  free_all();

  /* grow: 10 buffers grow by realloc, 24-120 bytes at a time, with small
   * allocations between them (a string builder, not doubling). */
  open_trace(d, "grow", "10 buffers grown by small reallocs, with small blocks between", 5);
  long buf[10];
  for (int k = 0; k < 10; k++) buf[k] = do_alloc(32);
  for (int step = 0; step < 300; step++) {
    long id = buf[rnd(10)];
    sizes[id] += 24 + rnd(97);
    fprintf(out, "realloc %ld %zu\n", id, sizes[id]);
    if (rnd(3) == 0) do_alloc(1 + rnd(48));
    if (nlive > 30 && rnd(2) == 0) { long k = rnd(nlive); if (live[k] >= 10) do_free_at(k); }
  }
  free_all();

  /* full: fill the heap with 6000 blocks, free 1 in 10, then allocate
   * 3000 blocks that fit nowhere but at the end. An implicit list walks
   * every block for each of them; an explicit list walks only the holes. */
  open_trace(d, "full", "6000 blocks, free 1 in 10, then 3000 bigger ones", 9);
  for (int k = 0; k < 6000; k++) do_alloc(16 + rnd(49));
  for (long k = nlive - 1; k >= 0; k -= 10) do_free_at(k);
  for (int k = 0; k < 3000; k++) do_alloc(100 + rnd(101));
  free_all();
  return 0;
}
