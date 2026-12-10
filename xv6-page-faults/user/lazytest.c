// lazytest: checks the lazystat() system call and its two counters.
// Course test program (lab xv6-page-faults); make test runs it.
//
//   lazytest call    lazystat() gives 0 0 to a fresh process, writes both
//                    counts, and returns -1 for an address it cannot write
//   lazytest trap    the first count: lazy pages filled by usertrap
//   lazytest copy    the second count: lazy pages filled by copyin,
//                    copyout and copyinstr
//
// Each prints one line that starts with "lazytest: ": "lazytest: <part> ok",
// or what went wrong.

#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/syscall.h"
#include "user/user.h"

#define PG 4096

#ifndef SYS_lazystat

int
main(void)
{
  printf("lazytest: no SYS_lazystat in kernel/syscall.h yet\n");
  exit(1);
}

#else

static char *part;

// The counts now, or exit with a message if lazystat() fails.
static void
counts(int c[2])
{
  c[0] = c[1] = -1;
  if (lazystat(c) != 0) {
    printf("lazytest: %s: lazystat() did not return 0\n", part);
    exit(1);
  }
}

// Check the counts after a step; exit with a message if they are wrong.
static void
want(char *after, int trap, int copy)
{
  int c[2];
  counts(c);
  if (c[0] != trap || c[1] != copy) {
    printf("lazytest: %s: after %s, lazystat gave %d %d, want %d %d\n", part,
           after, c[0], c[1], trap, copy);
    exit(1);
  }
}

// Run f in a child; give its exit status.
static int
child(int (*f)(void))
{
  int st = -2;
  int pid = fork();
  if (pid < 0) {
    printf("lazytest: %s: fork failed\n", part);
    exit(1);
  }
  if (pid == 0)
    exit(f());
  wait(&st);
  return st;
}

// ------------------------------------------------------------ call

static int
call(void)
{
  int c[2] = {-1, -1};
  if (lazystat(c) != 0) {
    printf("lazytest: call: lazystat() did not return 0\n");
    return 1;
  }
  if (c[0] != 0 || c[1] != 0) {
    printf("lazytest: call: a fresh process got %d %d, want 0 0\n", c[0], c[1]);
    return 1;
  }
  // Two pages past the end of this process's memory: nothing is there.
  char *past = sbrk(0) + 2 * PG;
  if (lazystat((int *)past) != -1) {
    printf("lazytest: call: lazystat(%p), past the end of memory, did not "
           "return -1\n", past);
    return 1;
  }
  // Address 0 is this program's code, which has no W bit.
  if (lazystat((int *)0) != -1) {
    printf("lazytest: call: lazystat(0), into read-only code, did not "
           "return -1\n");
    return 1;
  }
  printf("lazytest: call ok\n");
  return 0;
}

// ------------------------------------------------------------ trap

static char *lazy;

// A fresh child touches one lazy page of its own.
static int
touchone(void)
{
  int c[2];
  counts(c);
  if (c[0] != 0 || c[1] != 0)
    return 10 + (c[0] != 0 ? 1 : 2);
  char *q = sbrklazy(PG);
  q[0] = 1;
  counts(c);
  if (c[0] != 1 || c[1] != 0)
    return 20;
  return 0;
}

// A child that only reads its counts.
static int
fresh(void)
{
  int c[2];
  counts(c);
  return (c[0] == 0 && c[1] == 0) ? 0 : 30;
}

static int
trap(void)
{
  char *e = sbrk(PG);
  e[0] = 'e';
  want("a store to a page from sbrk() (eager)", 0, 0);

  lazy = sbrklazy(3 * PG);
  want("sbrklazy(3 pages)", 0, 0);
  if (lazy[0] != 0) {
    printf("lazytest: trap: a new lazy page did not read 0\n");
    return 1;
  }
  want("a load from lazy page 0", 1, 0);
  lazy[PG] = 'x';
  want("a store to lazy page 1", 2, 0);
  lazy[0] = 'y';
  lazy[PG + 8] = lazy[8];
  want("a store to page 0 and a load from it (both pages filled already)", 2, 0);
  lazy[2 * PG + 100] = 'z';
  want("a store in the middle of lazy page 2", 3, 0);

  int st = child(touchone);
  if (st == 11 || st == 12) {
    printf("lazytest: trap: a child of fork() did not start at 0 0\n");
    return 1;
  }
  if (st != 0) {
    printf("lazytest: trap: a child that filled one lazy page by a store "
           "did not get 1 0 (status %d)\n", st);
    return 1;
  }
  want("a child filled a lazy page of its own (it counts for the child only)",
       3, 0);
  // This child gets the slot of the process table the last child left.
  if (child(fresh) != 0) {
    printf("lazytest: trap: a new child, in the slot the last child left, did "
           "not start at 0 0\n");
    return 1;
  }
  printf("lazytest: trap ok\n");
  return 0;
}

// ------------------------------------------------------------ copy

static int
copy(void)
{
  char *p = sbrklazy(5 * PG);
  int fd = open("README", O_RDONLY);
  if (fd < 0) {
    printf("lazytest: copy: cannot open README\n");
    return 1;
  }
  // copyout: 200 bytes, the end of lazy page 0 and the start of lazy page 1.
  if (read(fd, p + PG - 100, 200) != 200) {
    printf("lazytest: copy: read() into lazy pages 0-1 did not return 200\n");
    return 1;
  }
  want("read() into lazy pages 0 and 1", 0, 2);
  if (read(fd, p + PG - 100, 200) != 200) {
    printf("lazytest: copy: a second read() did not return 200\n");
    return 1;
  }
  want("a second read() into the same two pages", 0, 2);
  close(fd);

  // copyin: write() to a pipe from lazy page 2 (xv6's pipe copies it in).
  int fds[2];
  char buf[8];
  if (pipe(fds) < 0) {
    printf("lazytest: copy: pipe() failed\n");
    return 1;
  }
  if (write(fds[1], p + 2 * PG, 8) != 8) {
    printf("lazytest: copy: write() from lazy page 2 did not return 8\n");
    return 1;
  }
  want("write() from lazy page 2", 0, 3);
  if (read(fds[0], buf, 8) != 8 || buf[0] != 0 || buf[7] != 0) {
    printf("lazytest: copy: the bytes from lazy page 2 were not 0\n");
    return 1;
  }
  close(fds[0]);
  close(fds[1]);

  // copyinstr: the name "README" ends at the end of page 2; its final 0 is
  // the first byte of lazy page 3.
  char *name = p + 3 * PG - 6;
  memmove(name, "README", 6);
  want("stores into page 2 (filled already)", 0, 3);
  fd = open(name, O_RDONLY);
  if (fd < 0) {
    printf("lazytest: copy: open() of a name that ends in lazy page 3 "
           "failed\n");
    return 1;
  }
  close(fd);
  want("open() of a name whose final 0 is in lazy page 3", 0, 4);

  // A copy that fails fills nothing and counts nothing: past the end.
  fd = open("README", O_RDONLY);
  if (read(fd, p + 5 * PG + 100, 10) != -1) {
    printf("lazytest: copy: read() past the end of memory did not return "
           "-1\n");
    return 1;
  }
  close(fd);
  want("a read() past the end of memory (it fails)", 0, 4);
  printf("lazytest: copy ok\n");
  return 0;
}

int
main(int argc, char *argv[])
{
  if (argc != 2) {
    printf("lazytest: usage: lazytest call|trap|copy\n");
    exit(1);
  }
  part = argv[1];
  if (strcmp(part, "call") == 0)
    exit(call());
  if (strcmp(part, "trap") == 0)
    exit(trap());
  if (strcmp(part, "copy") == 0)
    exit(copy());
  printf("lazytest: usage: lazytest call|trap|copy\n");
  exit(1);
}

#endif
