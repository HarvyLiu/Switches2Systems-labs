/* drive.c: the course's trace driver (given; written for this course).
 *
 *   ./drive [-c] [-t reps] file.trace ...    check and measure each trace
 *   ./drive -s file.trace ...                replay once, no checks, no output
 *
 * A trace is a text file, one request per line (the course's own format):
 *   # a comment
 *   alloc <id> <size>      p[id] = my_malloc(size)
 *   free <id>              my_free(p[id])
 *   realloc <id> <size>    p[id] = my_realloc(p[id], size)
 *
 * For each trace the driver
 *   1. replays it and checks every answer: not NULL, 16-aligned, inside
 *      the heap, not overlapping any live payload, and the payload bytes
 *      the driver wrote are still there at free, at realloc (the first
 *      min(old, new) bytes) and at the end. With -c it also calls my_check
 *      after every request. Then it calls arena_reset() and my_init() and
 *      replays the trace a second time with the same checks, so my_init
 *      must start an empty heap with an empty free list.
 *   2. prints the peak utilization: the most payload bytes live at once,
 *      divided by the heap's size at the end. The heap may never shrink:
 *      a request after which arena_hi() is lower than before fails (only
 *      the driver calls arena_reset).
 *   3. with -t, times reps more replays with no checks and prints the
 *      median as thousands of requests per second. Wall time changes from
 *      run to run: make score counts instructions instead.
 * Each trace runs in a child process (fork), so a crash or an endless loop
 * (a 20 s alarm) is reported with the trace line it happened at.
 *
 * -s replays every request through one_request() and nothing else: make
 * score counts the instructions run inside one_request (your my_malloc,
 * my_free and my_realloc, and all they call) with
 *   valgrind --tool=callgrind --toggle-collect=one_request ./drive -s ...
 *
 * Built with -DBASELINE (drive-base, on base/myalloc.c) it has no -c.
 */
#define _DEFAULT_SOURCE /* MAP_ANONYMOUS for mmap */
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "arena.h"
#include "myalloc.h"

#ifdef BASELINE
#define my_check() 0 /* your 41.2 allocator has no my_check_list */
#endif

typedef struct { char kind; long id; size_t size; long line; } Op;
typedef struct { Op *ops; long n, maxid; const char *name; } Trace;
typedef struct { char *p; size_t size; unsigned seed; int live; } Blk;

static Blk *blk;
static long *byaddr, nlive;
static char **ptrs;
/* shared with the parent: the trace line in progress, the pass, the results */
static volatile struct { long line; int pass; int ok; double util, mt; size_t heap; } *sh;

static void die(const char *msg) { fprintf(stderr, "%s\n", msg); exit(2); }

static void *xrealloc(void *p, size_t n) {
  void *q = realloc(p, n);
  if (q == NULL) die("drive: out of memory");
  return q;
}

static void read_trace(const char *path, Trace *t) {
  FILE *f = fopen(path, "r");
  if (!f) { fprintf(stderr, "drive: cannot open %s\n", path); exit(2); }
  long cap = 1024, lineno = 0, livecap = 1;
  char line[256], word[16];
  t->ops = xrealloc(NULL, cap * sizeof(Op));
  t->n = 0; t->maxid = -1; t->name = path;
  char *live = xrealloc(NULL, 1);
  live[0] = 0;
  while (fgets(line, sizeof line, f)) {
    lineno++;
    if (line[0] == '#' || line[0] == '\n') continue;
    Op op = {0};
    long id = -1;
    unsigned long size = 0;
    int k = sscanf(line, "%15s %ld %lu", word, &id, &size);
    if (k == 3 && strcmp(word, "alloc") == 0) op.kind = 'a';
    else if (k == 2 && strcmp(word, "free") == 0) op.kind = 'f';
    else if (k == 3 && strcmp(word, "realloc") == 0) op.kind = 'r';
    else { fprintf(stderr, "%s:%ld: cannot read this line\n", path, lineno); exit(2); }
    if (id < 0 || id > 1000000 || (op.kind != 'f' && (size == 0 || size > (1ul << 24)))) {
      fprintf(stderr, "%s:%ld: id must be 0 to 1000000, size 1 to 16777216\n", path, lineno);
      exit(2);
    }
    if (id >= livecap) {
      long nc = (id + 1) * 2;
      live = xrealloc(live, nc);
      memset(live + livecap, 0, nc - livecap);
      livecap = nc;
    }
    if ((op.kind == 'a') == (live[id] != 0)) {
      fprintf(stderr, "%s:%ld: id %ld is %s\n", path, lineno, id, live[id] ? "already live" : "not live");
      exit(2);
    }
    if (op.kind == 'a') live[id] = 1;
    if (op.kind == 'f') live[id] = 0;
    op.id = id; op.size = size; op.line = lineno;
    if (id > t->maxid) t->maxid = id;
    if (t->n == cap) t->ops = xrealloc(t->ops, (cap *= 2) * sizeof(Op));
    t->ops[t->n++] = op;
  }
  free(live);
  fclose(f);
}

/* The byte the driver writes at index i of a payload. */
static unsigned char pat(unsigned seed, size_t i) { return (unsigned char)(seed * 167u + i * 13u + (i >> 8)); }
static void fill(Blk *b) { for (size_t i = 0; i < b->size; i++) b->p[i] = (char)pat(b->seed, i); }
static int intact(Blk *b, size_t upto) {
  for (size_t i = 0; i < upto; i++) if ((unsigned char)b->p[i] != pat(b->seed, i)) return 0;
  return 1;
}

/* The live payloads, sorted by address in byaddr. */
static long find_pos(char *p) { /* the first index whose address is > p */
  long lo = 0, hi = nlive;
  while (lo < hi) { long m = (lo + hi) / 2; if (blk[byaddr[m]].p <= p) lo = m + 1; else hi = m; }
  return lo;
}
static const char *place_ok(long id) {
  Blk *b = &blk[id];
  if ((uintptr_t)b->p % 16) return "the payload is not 16-byte aligned";
  if (b->p < arena_lo() || b->p > arena_hi() || b->size > (size_t)(arena_hi() - b->p))
    return "the payload is not inside the heap";
  long pos = find_pos(b->p);
  if (pos > 0) { Blk *a = &blk[byaddr[pos - 1]]; if (a->p + a->size > b->p) return "the payload overlaps another live payload"; }
  if (pos < nlive && blk[byaddr[pos]].p < b->p + b->size) return "the payload overlaps another live payload";
  memmove(byaddr + pos + 1, byaddr + pos, (nlive - pos) * sizeof(long));
  byaddr[pos] = id;
  nlive++;
  return NULL;
}
static void unplace(long id) {
  long pos = find_pos(blk[id].p) - 1;
  while (byaddr[pos] != id) pos--;
  memmove(byaddr + pos, byaddr + pos + 1, (nlive - pos - 1) * sizeof(long));
  nlive--;
}

static int failed(const Trace *t, long i, int pass, const char *why) {
  const Op *o = &t->ops[i];
  printf("FAIL  %s line %ld (%s %ld", t->name, o->line, o->kind == 'a' ? "alloc" : o->kind == 'f' ? "free" : "realloc", o->id);
  if (o->kind != 'f') printf(" %zu", o->size);
  printf(")%s: %s\n", pass == 2 ? ", second replay" : "", why);
  return 0;
}

/* One replay with every check. Returns 1 if correct, the peak payload and
   the largest heap size seen. */
static int check_trace(const Trace *t, int every, int pass, size_t *peak_out, size_t *heap_out) {
  memset(blk, 0, (t->maxid + 1) * sizeof(Blk));
  nlive = 0;
  size_t live = 0, peak = 0;
  arena_reset();
  sh->pass = pass;
  if (my_init() != 0) { printf("FAIL  %s: my_init failed\n", t->name); return 0; }
  size_t top = (size_t)(arena_hi() - arena_lo());
  int ok = 1;
  for (long i = 0; i < t->n && ok; i++) {
    const Op *o = &t->ops[i];
    Blk *b = &blk[o->id];
    const char *why = NULL;
    sh->line = o->line;
    if (o->kind == 'a') {
      b->p = my_malloc(o->size); b->size = o->size; b->seed = (unsigned)i + 1; b->live = 1;
      if (!b->p) why = "my_malloc returned NULL";
      else if (!(why = place_ok(o->id))) { fill(b); live += o->size; }
    } else if (o->kind == 'f') {
      if (!intact(b, b->size)) why = "payload bytes changed while the block was allocated";
      else { unplace(o->id); my_free(b->p); b->live = 0; live -= b->size; }
    } else {
      if (!intact(b, b->size)) why = "payload bytes changed while the block was allocated";
      else {
        unplace(o->id);
        char *q = my_realloc(b->p, o->size);
        size_t keep = b->size < o->size ? b->size : o->size;
        live -= b->size;
        b->p = q; b->size = o->size; b->live = q != NULL;
        if (!q) why = "my_realloc returned NULL";
        else if (!intact(b, keep)) why = "my_realloc did not keep the old payload bytes";
        else if (!(why = place_ok(o->id))) { b->seed = (unsigned)i + 1; fill(b); live += o->size; }
      }
    }
    if (live > peak) peak = live;
    size_t now = (size_t)(arena_hi() - arena_lo());
    if (!why && now < top) why = "the heap shrank (only the driver may call arena_reset)";
    if (now > top) top = now;
    if (!why && every && my_check() != 0) why = "my_check found a problem after this request";
    if (why) ok = failed(t, i, pass, why);
  }
  for (long id = 0; ok && id <= t->maxid; id++)
    if (blk[id].live && !intact(&blk[id], blk[id].size))
      ok = failed(t, t->n - 1, pass, "a live payload changed by the end of the trace");
  *peak_out = peak;
  *heap_out = top;
  return ok;
}

/* One request, with no checks. make score counts the instructions inside
   this function (callgrind --toggle-collect=one_request); noipa keeps gcc
   from inlining or renaming it. */
__attribute__((noipa)) static int one_request(const Op *o) {
  if (o->kind == 'a') return (ptrs[o->id] = my_malloc(o->size)) != NULL;
  if (o->kind == 'f') { my_free(ptrs[o->id]); return 1; }
  return (ptrs[o->id] = my_realloc(ptrs[o->id], o->size)) != NULL;
}

/* One replay with no checks; its time in seconds, or -1 if a request failed. */
static double replay(const Trace *t) {
  struct timespec a, b;
  arena_reset();
  if (my_init() != 0) return -1;
  clock_gettime(CLOCK_MONOTONIC, &a);
  for (long i = 0; i < t->n; i++)
    if (!one_request(&t->ops[i])) return -1;
  clock_gettime(CLOCK_MONOTONIC, &b);
  return (double)(b.tv_sec - a.tv_sec) + (double)(b.tv_nsec - a.tv_nsec) * 1e-9;
}
static int cmpd(const void *x, const void *y) { double a = *(const double *)x, b = *(const double *)y; return (a > b) - (a < b); }
static double median(double *v, int n) { qsort(v, n, sizeof *v, cmpd); return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2; }

static const char *usage =
#ifdef BASELINE
  "usage: ./drive-base [-t reps] file.trace ...  or  ./drive-base -s file.trace ...";
#else
  "usage: ./drive [-c] [-t reps] file.trace ...  or  ./drive -s file.trace ...";
#endif

int main(int argc, char **argv) {
  int every = 0, silent = 0, reps = 0, i = 1;
  for (; i < argc && argv[i][0] == '-'; i++) {
#ifndef BASELINE
    if (!strcmp(argv[i], "-c")) every = 1; else
#endif
    if (!strcmp(argv[i], "-s")) silent = 1;
    else if (!strcmp(argv[i], "-t") && i + 1 < argc) reps = atoi(argv[++i]);
    else die(usage);
  }
  if (i == argc || reps < 0 || reps > 99 || (silent && (every || reps))) die(usage);
  sh = mmap(NULL, sizeof *sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
  if (sh == MAP_FAILED) die("drive: mmap failed");
  int all_ok = 1, ntr = 0;
  double sum_util = 0, sum_t = 0;
  long sum_ops = 0;
  if (!silent) {
    printf("%-18s %8s %4s %7s %9s", "trace", "requests", "ok", "util", "heap KiB");
    if (reps) printf(" %10s", "Kreq/s");
    printf("\n");
  }
  for (; i < argc; i++) {
    Trace t;
    read_trace(argv[i], &t);
    ptrs = xrealloc(NULL, (t.maxid + 1) * sizeof(char *));
    memset(ptrs, 0, (t.maxid + 1) * sizeof(char *));
    if (silent) {
      if (replay(&t) < 0) all_ok = 0;
      free(ptrs); free(t.ops);
      continue;
    }
    blk = xrealloc(NULL, (t.maxid + 1) * sizeof(Blk));
    byaddr = xrealloc(NULL, (t.maxid + 1) * sizeof(long));
    const char *shortname = strrchr(t.name, '/') ? strrchr(t.name, '/') + 1 : t.name;
    sh->line = 0; sh->pass = 0; sh->ok = 0;
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) die("drive: fork failed");
    if (pid == 0) {
      alarm(20);
      size_t peak = 0, heap = 0;
      int ok = check_trace(&t, every, 1, &peak, &heap) && check_trace(&t, every, 2, &peak, &heap);
      sh->heap = heap;
      sh->util = sh->heap ? (double)peak / (double)sh->heap : 0;
      sh->line = -1;
      if (ok && reps) {
        double tm[99];
        for (int r = 0; r < reps; r++) tm[r] = replay(&t);
        sh->mt = median(tm, reps);
      }
      sh->ok = ok;
      fflush(stdout);
      _exit(0);
    }
    int st;
    waitpid(pid, &st, 0);
    if (WIFEXITED(st) && WEXITSTATUS(st) != 0) { /* a sanitizer stopped it */
      printf("FAIL  %s line %ld%s: stopped with exit status %d (see the report above)\n", t.name, sh->line,
             sh->pass == 2 ? ", second replay" : "", WEXITSTATUS(st));
      sh->ok = 0;
    } else if (WIFSIGNALED(st)) {
      int sig = WTERMSIG(st);
      if (sh->line < 0)
        printf("FAIL  %s: %s while timing\n", t.name, sig == SIGALRM ? "took more than 20 s" : "crashed");
      else
        printf("FAIL  %s line %ld%s: %s\n", t.name, sh->line, sh->pass == 2 ? ", second replay" : "",
               sig == SIGALRM ? "took more than 20 s (a loop in the free list?)"
               : sig == SIGSEGV ? "crashed with a segmentation fault (run ./drive -c to check the heap after every request)"
               : "crashed");
      sh->ok = 0;
    }
    all_ok &= sh->ok;
    if (!sh->ok) printf("%-18s %8ld %4s\n", shortname, t.n, "no");
    else {
      printf("%-18s %8ld %4s %6.1f%% %9.1f", shortname, t.n, "yes", 100 * sh->util, sh->heap / 1024.0);
      if (reps) printf(" %10.0f", t.n / sh->mt / 1000);
      printf("\n");
      ntr++; sum_util += sh->util; sum_t += sh->mt; sum_ops += t.n;
    }
    free(ptrs); free(t.ops); free(blk); free(byaddr);
  }
  if (!silent && ntr > 1) {
    printf("%-18s %8ld %4s %6.1f%% %9s", "all (mean util)", sum_ops, all_ok ? "yes" : "no", 100 * sum_util / ntr, "");
    if (reps) printf(" %10.0f", sum_ops / sum_t / 1000);
    printf("\n");
  }
  return all_ok ? 0 : 1;
}
