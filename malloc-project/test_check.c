/* test_check.c: does my_check find a broken free list? (given; part of
 * checkpoint 1, make test-list). Built with AddressSanitizer and UBSan.
 *
 * Each case builds the same small heap: nine my_malloc(40) (64-byte
 * blocks, called a to i here), then my_free(b) and my_free(h), so b and h
 * are free and every other block is in use. It then breaks the heap in
 * one way, through the layout of README.md (in a free block, next at
 * payload offset 0 and prev at payload offset 8), and expects my_check()
 * to report it. Each case runs in a child process, so a crash or an
 * endless loop (a 5 s alarm) is reported as that case's failure.
 */
#define _DEFAULT_SOURCE
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "arena.h"
#include "myalloc.h"

#define NB 9
static char *p[NB]; /* payloads a..i */

static char *hdr(int k) { return p[k] - 8; }
static size_t word(const char *at) { size_t w; memcpy(&w, at, sizeof w); return w; }
static void set_word(char *at, size_t w) { memcpy(at, &w, sizeof w); }
static char *link_at(int k, int which) { char *l; memcpy(&l, p[k] + 8 * which, sizeof l); return l; }
static void set_link(int k, int which, char *v) { memcpy(p[k] + 8 * which, &v, sizeof v); }
static long off(int k) { return (long)(hdr(k) - arena_lo()); }

/* Sets or clears the in-use bit in block k's header and footer. */
static void set_used(int k, int used) {
  size_t tag = word(hdr(k));
  size_t size = tag & ~(size_t)15;
  tag = used ? (tag | 1) : (tag & ~(size_t)1);
  set_word(hdr(k), tag);
  set_word(hdr(k) + size - 8, tag);
}

static const char *names[] = {"a", "b", "c", "d", "e", "f", "g", "h", "i"};

/* The heap every case starts from; prints its own FAIL line. */
static int build(void) {
  arena_reset();
  int ok = my_init() == 0;
  for (int k = 0; ok && k < NB; k++)
    ok = (p[k] = my_malloc(40)) != NULL;
  if (!ok) { printf("FAIL  check: nine my_malloc(40) on a new heap failed (checkpoint 1)\n"); return 0; }
  my_free(p[1]);
  my_free(p[7]);
  for (int k = 1; k < NB; k += 6) /* b and h */
    if (word(hdr(k)) & 1) {
      printf("FAIL  check: my_free(%s) did not mark %s (at %ld) free: bit 0 of its header is still set (checkpoint 1)\n", names[k], names[k], off(k));
      return 0;
    }
  return 1;
}

/* Which of b (1) and h (7) has a prev link that is not NULL: -1 if neither. */
static int linked_back(void) {
  if (link_at(1, 1) != NULL) return 1;
  if (link_at(7, 1) != NULL) return 7;
  return -1;
}

/* Runs one case in a child. The child prints its own FAIL line, or
   nothing; the parent prints PASS, or names a crash or a timeout. */
static int run(const char *what, int (*fn)(void)) {
  fflush(stdout);
  pid_t pid = fork();
  if (pid < 0) { perror("fork"); exit(2); }
  if (pid == 0) {
    alarm(5);
    int ok = fn();
    fflush(stdout);
    _exit(ok ? 0 : 1);
  }
  int st;
  waitpid(pid, &st, 0);
  if (WIFEXITED(st) && WEXITSTATUS(st) == 0) {
    printf("PASS  check: %s\n", what);
    return 1;
  }
  if (WIFSIGNALED(st) && WTERMSIG(st) == SIGALRM)
    printf("FAIL  check: %s: my_check did not return within 5 s (does your list walk stop after as many blocks as the heap has free ones?) (checkpoint 1)\n", what);
  else if (WIFSIGNALED(st))
    printf("FAIL  check: %s: the test crashed (signal %d) (checkpoint 1)\n", what, WTERMSIG(st));
  else if (WEXITSTATUS(st) != 1)
    printf("FAIL  check: %s: the test stopped with exit status %d (checkpoint 1)\n", what, WEXITSTATUS(st));
  return 0;
}

static int healthy(void) {
  if (!build()) return 0;
  int n = my_check();
  if (n != 0) { printf("FAIL  check: a healthy heap (b and h free): my_check found %d problems, want 0 (checkpoint 1)\n", n); return 0; }
  return 1;
}

static int expect_found(const char *broke) {
  int n = my_check();
  if (n == 0) { printf("FAIL  check: %s, and my_check found 0 problems (checkpoint 1)\n", broke); return 0; }
  return 1;
}

static int bad_prev(void) {
  char msg[160];
  if (!build()) return 0;
  int k = linked_back();
  if (k < 0) {
    printf("FAIL  check: neither free block (b at %ld, h at %ld) has a prev link at payload offset 8 (README.md: the free-list layout) (checkpoint 1)\n", off(1), off(7));
    return 0;
  }
  set_link(k, 1, NULL);
  snprintf(msg, sizeof msg, "set the prev link of %s (the free block at %ld) to NULL", names[k], off(k));
  return expect_found(msg);
}

static int left_out(void) {
  char msg[160];
  if (!build()) return 0;
  set_used(4, 0);
  snprintf(msg, sizeof msg, "marked e (at %ld) free in its header and footer, but not on the list", off(4));
  return expect_found(msg);
}

static int used_on_list(void) {
  char msg[160];
  if (!build()) return 0;
  set_used(1, 1);
  snprintf(msg, sizeof msg, "marked b (at %ld) in use in its header and footer, but left it on the list", off(1));
  return expect_found(msg);
}

static int cycle(void) {
  char msg[160];
  if (!build()) return 0;
  int k = linked_back();
  if (k < 0) {
    printf("FAIL  check: neither free block (b at %ld, h at %ld) has a prev link at payload offset 8 (README.md: the free-list layout) (checkpoint 1)\n", off(1), off(7));
    return 0;
  }
  int other = k == 1 ? 7 : 1;
  set_link(k, 0, hdr(other)); /* k's next goes back to the other free block */
  snprintf(msg, sizeof msg, "set the next link of %s (at %ld) to %s (at %ld): a cycle", names[k], off(k), names[other], off(other));
  /* A check that never stops may print without end: hide its lines here. */
  if (freopen("/dev/null", "w", stderr) == NULL) return 0;
  return expect_found(msg);
}

int main(void) {
  if (!run("a healthy heap: my_check finds 0 problems", healthy)) return 1;
  if (!run("a prev link that does not point back is found", bad_prev)) return 1;
  if (!run("a free block that is not on the list is found", left_out)) return 1;
  if (!run("a block in use that is still on the list is found", used_on_list)) return 1;
  if (!run("a cycle in the list is found, and my_check returns", cycle)) return 1;
  return 0;
}
