// Course test program for lab scheduling-policies (checkpoint "ticks").
// tickstest checks the ticks that getpinfo() reports: the timer ticks that
// ended one of a process's time slices. It prints one line per test:
// "<test>: ok", or what went wrong.
//   spin   a child that never stops computing collects ticks: at least 10
//          while its parent sleeps in pause(20)
//   sleep  a child that sleeps in pause() all that time collects at most 3
//   fresh  a new process (in a slot of proc[] that one of those children
//          used) starts again from 0 or 1 ticks
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

static struct pstat ps;

// The ticks of pid in a fresh getpinfo(), or -1 (with test's line printed).
static int
ticks_of(char *test, int pid)
{
  int r = getpinfo(&ps);
  if (r != 0) {
    printf("%s: getpinfo() gave %d, want 0\n", test, r);
    return -1;
  }
  for (int i = 0; i < NPROC; i++)
    if (ps.inuse[i] && ps.pid[i] == pid)
      return ps.ticks[i];
  printf("%s: getpinfo() shows no slot in use with pid %d\n", test, pid);
  return -1;
}

int
main(int argc, char *argv[])
{
  int ready[2];
  char c;
  int failed = 0;

  pipe(ready);
  int spinner = fork();
  if (spinner == 0) {
    write(ready[1], "s", 1);
    volatile unsigned long n = 0;
    for (;;)
      n++;
  }
  int sleeper = fork();
  if (sleeper == 0) {
    write(ready[1], "z", 1);
    for (;;)
      pause(1000);
  }
  read(ready[0], &c, 1);
  read(ready[0], &c, 1);

  int s0 = ticks_of("spin", spinner);
  int z0 = ticks_of("sleep", sleeper);
  pause(20);
  int s1 = ticks_of("spin", spinner);
  int z1 = ticks_of("sleep", sleeper);
  kill(spinner);
  kill(sleeper);
  wait(0);
  wait(0);

  if (s0 < 0 || s1 < 0)
    failed = 1;
  else if (s1 - s0 < 10) {
    printf("spin: a computing child got %d ticks during pause(20), want at least 10\n", s1 - s0);
    failed = 1;
  } else
    printf("spin: ok\n");

  if (z0 < 0 || z1 < 0)
    failed = 1;
  else if (z1 - z0 > 3) {
    printf("sleep: a child sleeping in pause() got %d ticks during pause(20), want at most 3\n", z1 - z0);
    failed = 1;
  } else
    printf("sleep: ok\n");

  // The two children's slots are free again; fork() takes the first free
  // slot of proc[], so the new child gets a slot one of them used.
  int fresh[2];
  pipe(fresh);
  int pid = fork();
  if (pid == 0) {
    int t = ticks_of("fresh", getpid());
    write(fresh[1], &t, sizeof(t));
    exit(0);
  }
  int t = -1;
  read(fresh[0], &t, sizeof(t));
  wait(0);
  if (t < 0)
    failed = 1;
  else if (t > 1) {
    printf("fresh: a new process already has %d ticks, want 0 or 1\n", t);
    failed = 1;
  } else
    printf("fresh: ok\n");
  exit(failed);
}
