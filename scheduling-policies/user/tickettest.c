// Course test program for lab scheduling-policies (checkpoint "tickets").
// tickettest checks settickets() and getpinfo(). It runs five tests in
// order and prints one line for each: "<test>: ok", or what went wrong.
//   default  a new process has 1 ticket, and getpinfo() sees it
//   set      settickets(5) gives 0, and getpinfo() then shows 5 tickets
//   bad      settickets(0) and settickets(-5) give -1 and change nothing
//   inherit  a child of fork() starts with its parent's tickets; then
//            each one's settickets() changes only its own
//   badptr   getpinfo() gives -1 for an address the process cannot write
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

static struct pstat ps;

// getpinfo() into ps, then the slot that holds pid. On a problem, print
// it as test's line and give -1.
static int
info(char *test, int pid)
{
  int r = getpinfo(&ps);
  if (r != 0) {
    printf("%s: getpinfo() gave %d, want 0\n", test, r);
    return -1;
  }
  for (int i = 0; i < NPROC; i++)
    if (ps.inuse[i] && ps.pid[i] == pid)
      return i;
  printf("%s: getpinfo() shows no slot in use with pid %d\n", test, pid);
  return -1;
}

static int
test_default(void)
{
  int i = info("default", getpid());
  if (i < 0)
    return 0;
  if (ps.tickets[i] != 1) {
    printf("default: a new process has %d tickets, want 1\n", ps.tickets[i]);
    return 0;
  }
  int n = 0;
  for (int j = 0; j < NPROC; j++)
    n += ps.inuse[j] != 0;
  if (n < 3) {
    printf("default: getpinfo() shows %d slots in use, want at least 3 (init, sh and tickettest)\n", n);
    return 0;
  }
  if (info("default", 1) < 0)
    return 0;
  return 1;
}

static int
test_set(void)
{
  int r = settickets(5);
  if (r != 0) {
    printf("set: settickets(5) gave %d, want 0\n", r);
    return 0;
  }
  int i = info("set", getpid());
  if (i < 0)
    return 0;
  if (ps.tickets[i] != 5) {
    printf("set: after settickets(5), getpinfo() shows %d tickets, want 5\n", ps.tickets[i]);
    return 0;
  }
  return 1;
}

static int
test_bad(void)
{
  int r = settickets(0);
  if (r != -1) {
    printf("bad: settickets(0) gave %d, want -1\n", r);
    return 0;
  }
  r = settickets(-5);
  if (r != -1) {
    printf("bad: settickets(-5) gave %d, want -1\n", r);
    return 0;
  }
  int i = info("bad", getpid());
  if (i < 0)
    return 0;
  if (ps.tickets[i] != 5) {
    printf("bad: after settickets(0) and settickets(-5), getpinfo() shows %d tickets, want 5\n", ps.tickets[i]);
    return 0;
  }
  return 1;
}

static int
test_inherit(void)
{
  int up[2], down[2];
  char c;

  if (pipe(up) < 0 || pipe(down) < 0) {
    printf("inherit: pipe() failed\n");
    return 0;
  }
  int pid = fork();
  if (pid < 0) {
    printf("inherit: fork() failed\n");
    return 0;
  }
  if (pid == 0) {
    close(up[0]);
    close(down[1]);
    int i = info("inherit", getpid());
    if (i < 0)
      exit(1);
    if (ps.tickets[i] != 5) {
      printf("inherit: a child of a 5-ticket parent has %d tickets, want 5\n", ps.tickets[i]);
      exit(1);
    }
    if (settickets(3) != 0) {
      printf("inherit: settickets(3) in the child failed\n");
      exit(1);
    }
    write(up[1], "x", 1);
    read(down[0], &c, 1); // stay alive until the parent has looked
    exit(0);
  }
  close(up[1]);
  close(down[0]);
  int ok = 0, st = 0;
  if (read(up[0], &c, 1) == 1) {
    int i = info("inherit", pid);
    int me = i < 0 ? -1 : info("inherit", getpid());
    if (i >= 0 && me >= 0) {
      if (ps.tickets[i] != 3)
        printf("inherit: after the child's settickets(3), getpinfo() shows %d tickets for it, want 3\n", ps.tickets[i]);
      else if (ps.tickets[me] != 5)
        printf("inherit: after the child's settickets(3), the parent has %d tickets, want 5\n", ps.tickets[me]);
      else
        ok = 1;
    }
  }
  close(down[1]);
  close(up[0]);
  wait(&st);
  return ok && st == 0;
}

static int
test_badptr(void)
{
  // Address 0 holds the program's code, which is not writable; the
  // address two pages past the end of its memory is not mapped at all.
  int r = getpinfo((struct pstat *)0);
  if (r != -1) {
    printf("badptr: getpinfo(0) gave %d, want -1 (address 0 holds the program's code)\n", r);
    return 0;
  }
  char *end = sbrk(0);
  r = getpinfo((struct pstat *)(end + 8192));
  if (r != -1) {
    printf("badptr: getpinfo() at an address past the process's memory gave %d, want -1\n", r);
    return 0;
  }
  return 1;
}

int
main(int argc, char *argv[])
{
  struct {
    char *name;
    int (*fn)(void);
  } tests[] = {
    {"default", test_default}, {"set", test_set},       {"bad", test_bad},
    {"inherit", test_inherit}, {"badptr", test_badptr},
  };
  int failed = 0;

  for (int i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
    if (tests[i].fn())
      printf("%s: ok\n", tests[i].name);
    else
      failed = 1;
  }
  exit(failed);
}
