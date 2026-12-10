// Course test program: copy-on-write fork together with xv6's lazy
// sbrklazy(), with read(), and with the stack's guard page. Each test
// prints one line, "<name>: ok" or "<name>: <what went wrong>". Every
// test except nocopy also passes on xv6 as it comes (a fork that
// copies everything); nocopy checks that fork did not copy.
//
//   cowlazy                 run every test, in this order
//   cowlazy lazyfork noleak run only the named tests

#include "kernel/types.h"
#include "user/user.h"

#define PG 4096

static void
fail(char *msg)
{
  printf("%s\n", msg);
  exit(1);
}

// wait for the one child and give its exit status.
static int
waitchild(void)
{
  int st = -1;
  if (wait(&st) < 0)
    fail("wait failed");
  return st;
}

// count the free physical pages: grow the process one page at a
// time with the eager sbrk() until it fails, then shrink it back
// (the same method as usertests' countfree).
static int
countfree(void)
{
  int n = 0;
  char *sz0 = sbrk(0);
  while (sbrk(PG) != SBRK_ERROR)
    n++;
  sbrk(-(sbrk(0) - sz0));
  return n;
}

// a parent with one touched lazy page and three untouched lazy pages
// forks; the child writes both kinds.
static void
lazyfork(void)
{
  printf("lazyfork: ");
  char *p = sbrklazy(4 * PG);
  if (p == SBRK_ERROR)
    fail("sbrklazy failed");
  p[0] = 1; // page 0 now exists; pages 1-3 do not
  int pid = fork();
  if (pid < 0)
    fail("fork failed");
  if (pid == 0) {
    if (p[0] != 1)
      fail("child: wrong value in page 0");
    p[0] = 2; // a write to a page the parent has too
    if (p[PG] != 0)
      fail("child: lazy page 1 is not zero");
    p[PG] = 3; // a lazy page, in the child only
    exit(0);
  }
  if (waitchild() != 0)
    exit(1);
  if (p[0] != 1)
    fail("parent: the child's write to page 0 reached the parent");
  if (p[PG] != 0)
    fail("parent: the child's write to lazy page 1 reached the parent");
  sbrk(-4 * PG);
  printf("ok\n");
}

// read() in the child into a page the parent has too, and into a lazy
// page: the kernel writes both, with no page fault in user mode.
static void
lazyread(void)
{
  printf("lazyread: ");
  char *p = sbrklazy(3 * PG);
  if (p == SBRK_ERROR)
    fail("sbrklazy failed");
  p[0] = 'P';
  int fds[2];
  if (pipe(fds) < 0)
    fail("pipe failed");
  int pid = fork();
  if (pid < 0)
    fail("fork failed");
  if (pid == 0) {
    if (read(fds[0], p, 1) != 1)
      fail("child: read into page 0 failed");
    if (read(fds[0], p + 2 * PG, 1) != 1)
      fail("child: read into lazy page 2 failed");
    if (p[0] != 'a' || p[2 * PG] != 'b')
      fail("child: read the wrong bytes");
    exit(0);
  }
  if (write(fds[1], "ab", 2) != 2)
    fail("write failed");
  int st = waitchild();
  close(fds[0]);
  close(fds[1]);
  if (st != 0)
    exit(1);
  if (p[0] != 'P')
    fail("parent: the child's read() changed the parent's page 0");
  if (p[2 * PG] != 0)
    fail("parent: the child's read() reached the parent's lazy page 2");
  sbrk(-3 * PG);
  printf("ok\n");
}

// fork a process of 2000 written pages: the child counts how many free
// pages are left. A fork that copies uses more than 2000 of them.
static void
nocopy(void)
{
  enum { N = 2000 };
  printf("nocopy: ");
  char *p = sbrk(N * PG);
  if (p == SBRK_ERROR)
    fail("sbrk failed");
  for (int i = 0; i < N; i++)
    p[i * PG] = i;
  int before = countfree();
  int pid = fork();
  if (pid < 0)
    fail("fork failed");
  if (pid == 0) {
    int after = countfree();
    if (before - after > 200) {
      printf("fork used %d pages for a %d-page process\n", before - after, N);
      exit(1);
    }
    exit(0);
  }
  if (waitchild() != 0)
    exit(1);
  sbrk(-N * PG);
  printf("ok\n");
}

// ten children each write every page they share with the parent and
// exit; the parent writes one page after each. No page may be lost.
static void
noleak(void)
{
  enum { N = 100 };
  printf("noleak: ");
  char *p = sbrk(N * PG);
  if (p == SBRK_ERROR)
    fail("sbrk failed");
  memset(p, 7, N * PG);
  int before = countfree();
  for (int round = 0; round < 10; round++) {
    int pid = fork();
    if (pid < 0)
      fail("fork failed");
    if (pid == 0) {
      for (int i = 0; i < N; i++)
        p[i * PG] = round;
      exit(0);
    }
    if (waitchild() != 0)
      exit(1);
    p[(round % N) * PG] = 9;
  }
  int after = countfree();
  if (after != before) {
    printf("lost %d free pages\n", before - after);
    exit(1);
  }
  sbrk(-N * PG);
  printf("ok\n");
}

// read() into the stack's guard page (the page below the one-page
// stack, mapped without PTE_U) must fail, in a forked child too.
static void
guard(void)
{
  printf("guard: ");
  int fds[2];
  if (pipe(fds) < 0)
    fail("pipe failed");
  char *g = (char *)(((uint64)&fds & ~(uint64)(PG - 1)) - PG);
  if (write(fds[1], "gg", 2) != 2)
    fail("write failed");
  if (read(fds[0], g, 1) != -1)
    fail("read() into the guard page did not fail");
  int pid = fork();
  if (pid < 0)
    fail("fork failed");
  if (pid == 0) {
    if (read(fds[0], g, 1) != -1)
      fail("child: read() into the guard page did not fail");
    exit(0);
  }
  int st = waitchild();
  close(fds[0]);
  close(fds[1]);
  if (st != 0)
    exit(1);
  printf("ok\n");
}

struct test {
  char *name;
  void (*f)(void);
} tests[] = {
  {"lazyfork", lazyfork},
  {"lazyread", lazyread},
  {"nocopy", nocopy},
  {"noleak", noleak},
  {"guard", guard},
};
#define NTEST (sizeof(tests) / sizeof(tests[0]))

int
main(int argc, char *argv[])
{
  if (argc == 1) {
    for (int i = 0; i < NTEST; i++)
      tests[i].f();
    printf("ALL COWLAZY TESTS PASSED\n");
    exit(0);
  }
  for (int a = 1; a < argc; a++) {
    int found = 0;
    for (int i = 0; i < NTEST; i++) {
      if (strcmp(argv[a], tests[i].name) == 0) {
        tests[i].f();
        found = 1;
      }
    }
    if (!found) {
      printf("cowlazy: no test %s (lazyfork lazyread nocopy noleak guard)\n", argv[a]);
      exit(1);
    }
  }
  exit(0);
}
