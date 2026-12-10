// Course test program for lab scheduling-policies (checkpoint "lottery").
// lotterytest [ticks [tickets...]]: start one child per tickets value
// (default: 30 20 10), each computing forever with that many lottery
// tickets; sleep for [ticks] clock ticks (default 300); then print how many
// ticks each child got meanwhile, from getpinfo(). make test checks the
// shares on the host; this program does no statistics.
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

#define MAXCHILD 8

static struct pstat ps;

static int
ticks_of(int pid)
{
  for (int i = 0; i < NPROC; i++)
    if (ps.inuse[i] && ps.pid[i] == pid)
      return ps.ticks[i];
  return -1;
}

int
main(int argc, char *argv[])
{
  int duration = 300;
  int tix[MAXCHILD] = {30, 20, 10};
  int n = 3;
  int pids[MAXCHILD], start[MAXCHILD];
  int ready[2], go[2];
  char c;

  if (argc > 1)
    duration = atoi(argv[1]);
  if (argc > 2) {
    n = 0;
    for (int i = 2; i < argc && n < MAXCHILD; i++)
      tix[n++] = atoi(argv[i]);
  }

  // A sleeping process is not in the draw. When pause() below ends, this
  // process has to win a draw to run again, so it holds many tickets.
  int r = settickets(1000);
  if (r != 0) {
    printf("lotterytest: settickets(1000) gave %d, want 0\n", r);
    exit(1);
  }

  pipe(ready);
  pipe(go);
  for (int i = 0; i < n; i++) {
    int pid = fork();
    if (pid == 0) {
      close(go[1]);
      if (settickets(tix[i]) != 0)
        printf("lotterytest: settickets(%d) failed in child %d\n", tix[i], i);
      write(ready[1], "r", 1);
      read(go[0], &c, 1); // wait for the start
      volatile unsigned long spin = 0;
      for (;;)
        spin++;
    }
    pids[i] = pid;
  }
  close(go[0]);
  for (int i = 0; i < n; i++)
    read(ready[0], &c, 1);

  r = getpinfo(&ps);
  if (r != 0) {
    printf("lotterytest: getpinfo() gave %d, want 0\n", r);
    for (int i = 0; i < n; i++)
      kill(pids[i]);
    for (int i = 0; i < n; i++)
      wait(0);
    exit(1);
  }
  for (int i = 0; i < n; i++)
    start[i] = ticks_of(pids[i]);
  write(go[1], "gogogogo", n); // start them all at once
  pause(duration);
  getpinfo(&ps);

  printf("lotterytest: %d ticks, %d children\n", duration, n);
  for (int i = 0; i < n; i++)
    printf("lotterytest: child %d (%d ticket%s) ran %d ticks\n", i, tix[i], tix[i] == 1 ? "" : "s",
           ticks_of(pids[i]) - start[i]);
  for (int i = 0; i < n; i++)
    kill(pids[i]);
  for (int i = 0; i < n; i++)
    wait(0);
  printf("lotterytest: done\n");
  exit(0);
}
