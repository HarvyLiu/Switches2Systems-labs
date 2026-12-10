// Course test program (lab sleep-wakeup): checks the kernel semaphores
// whose semdown() and semup() you write in kernel/sysproc.c.
//
//   semtest count   semdown() passes at once while the value is above 0,
//                   and semup() adds one
//   semtest sleep   a waiter sleeps (state SLEEPING, not RUNNABLE), and
//                   one semup() lets exactly one of two waiters through
//   semtest kill    kill() gets a waiting process out of semdown()
//   semtest race    two processes hand a turn back and forth 200 times
//                   (make test-race builds the kernel with
//                   -DWIDEN_SLEEP_RACE first)
//   semtest         all four, in this order, up to the first failure
//
// Each prints "semtest: <test> ok", or a line "semtest: <test>: ..." that
// says what went wrong. A process stuck in semdown() does not hang
// semtest: it waits a few seconds, says what it saw, and cleans up.
#include "kernel/types.h"
#include "user/user.h"

// enum procstate in kernel/proc.h
#define SLEEPING 2
#define ZOMBIE 5
static char *states[] = {"UNUSED", "USED", "SLEEPING", "RUNNABLE", "RUNNING", "ZOMBIE"};

#define ROUNDS 200

static char *
statename(int st)
{
  if (st == -1)
    return "gone";
  if (st >= 0 && st <= ZOMBIE)
    return states[st];
  return "unknown";
}

// Wait up to ticks clock ticks (10 a second) for process pid to exit.
// 1 if it did (it is then a ZOMBIE until wait() collects it), else 0.
static int
exits_within(int pid, int ticks)
{
  for (int t = 0;; t++) {
    int st = procstate(pid);
    if (st == ZOMBIE || st == -1)
      return 1;
    if (t >= ticks)
      return 0;
    pause(1);
  }
}

// After a failure: kill a process that may be stuck in semdown(), give
// the semaphore some turns, and collect the process if it leaves.
static void
cleanup(int pid, int s)
{
  kill(pid);
  for (int i = 0; i < 4; i++)
    semup(s);
  if (exits_within(pid, 20))
    wait(0);
}

static int
newsem(char *test, int value)
{
  int s = semcreate(value);
  if (s < 0) {
    printf("semtest: %s: semcreate(%d) returned %d (are all 64 semaphores used? reboot xv6)\n",
           test, value, s);
    exit(1);
  }
  return s;
}

// In a child: each call must return 0, or the child says so and exits 1.
static void
want0(char *test, int got, char *what)
{
  if (got != 0) {
    printf("semtest: %s: %s returned %d, want 0\n", test, what, got);
    exit(1);
  }
}

// Collect child pid, which has exited. 1 if it exited 0. If it exited 1,
// it has printed why already.
static int
collect(int pid)
{
  int xs = -2, w;
  while ((w = wait(&xs)) != pid && w != -1)
    ;
  return w == pid && xs == 0;
}

static int
count(void)
{
  int two = newsem("count", 2), zero = newsem("count", 0);
  int pid = fork();
  if (pid == 0) {
    want0("count", semdown(two), "the first semdown() on a semaphore made with value 2");
    want0("count", semdown(two), "the second semdown() on it");
    want0("count", semup(two), "semup() on it");
    want0("count", semdown(two), "semdown() after that semup()");
    want0("count", semup(zero), "semup() on a semaphore made with value 0");
    want0("count", semup(zero), "a second semup() on it");
    want0("count", semdown(zero), "semdown() after those two semup()s");
    want0("count", semdown(zero), "a second semdown() after them");
    exit(0);
  }
  if (!exits_within(pid, 30)) {
    printf("semtest: count: a process doing semdown, semdown, semup, semdown on value 2, then "
           "semup, semup, semdown, semdown on value 0 is still %s after 3 s, want none of them to wait\n",
           statename(procstate(pid)));
    cleanup(pid, two);
    cleanup(pid, zero);
    return 0;
  }
  if (!collect(pid))
    return 0;
  printf("semtest: count ok\n");
  return 1;
}

// In a child: wait in semdown(s), which must return 0.
static void
waiter(char *test, int s)
{
  want0(test, semdown(s), "semdown()");
  exit(0);
}

// Is process pid asleep? If not, say so (what) and clean up.
static int
asleep(char *test, int pid, int s, char *what)
{
  int st = procstate(pid);
  if (st == SLEEPING)
    return 1;
  if (st == ZOMBIE) {
    if (collect(pid))
      printf("semtest: %s: %s returned from semdown() on a semaphore with value 0, want it to wait\n",
             test, what);
    return 0;
  }
  printf("semtest: %s: %s, waiting in semdown(), is %s, want SLEEPING (wait by sleeping, not spinning)\n",
         test, what, statename(st));
  cleanup(pid, s);
  return 0;
}

static int
sleeptest(void)
{
  int s = newsem("sleep", 0);
  int a = fork();
  if (a == 0)
    waiter("sleep", s);
  pause(5);
  if (!asleep("sleep", a, s, "a process"))
    return 0;
  int b = fork();
  if (b == 0)
    waiter("sleep", s);
  pause(5);
  if (!asleep("sleep", b, s, "a second process")) {
    cleanup(a, s);
    return 0;
  }

  // One semup(): one of the two waiters, either one, may go.
  int r = semup(s);
  if (r != 0) {
    printf("semtest: sleep: semup() returned %d, want 0\n", r);
    cleanup(a, s);
    cleanup(b, s);
    return 0;
  }
  int first = -1, other = -1;
  for (int t = 0; t <= 30 && first < 0; t++) {
    if (procstate(a) == ZOMBIE)
      first = a, other = b;
    else if (procstate(b) == ZOMBIE)
      first = b, other = a;
    else
      pause(1);
  }
  if (first < 0) {
    printf("semtest: sleep: after semup(), neither waiter left semdown() within 3 s (they are %s and %s), "
           "want one to\n", statename(procstate(a)), statename(procstate(b)));
    cleanup(a, s);
    cleanup(b, s);
    return 0;
  }
  if (!collect(first)) {
    cleanup(other, s);
    return 0;
  }
  pause(5);
  int st = procstate(other);
  if (st == ZOMBIE) {
    collect(other);
    printf("semtest: sleep: one semup() let both waiters out of semdown(), want one (the value was 1)\n");
    return 0;
  }
  if (st != SLEEPING) {
    printf("semtest: sleep: after one semup(), the waiter that did not get it is %s, want SLEEPING again\n",
           statename(st));
    cleanup(other, s);
    return 0;
  }

  // A second semup() for the other one.
  semup(s);
  if (!exits_within(other, 30)) {
    printf("semtest: sleep: after a second semup(), the other waiter is still %s after 3 s, "
           "want it to leave semdown()\n", statename(procstate(other)));
    cleanup(other, s);
    return 0;
  }
  if (!collect(other))
    return 0;
  printf("semtest: sleep ok\n");
  return 1;
}

static int
killtest(void)
{
  int s = newsem("kill", 0);
  int pid = fork();
  if (pid == 0) {
    semdown(s);
    exit(0);
  }
  pause(5);
  if (!asleep("kill", pid, s, "a process"))
    return 0;
  kill(pid);
  if (!exits_within(pid, 30)) {
    printf("semtest: kill: a process killed while it waits in semdown() is still %s after 3 s, "
           "want it to leave semdown()\n", statename(procstate(pid)));
    cleanup(pid, s);
    return 0;
  }
  int xs = 0;
  wait(&xs);
  if (xs != -1) {
    printf("semtest: kill: the killed process exited with %d, want -1 (as killed processes do)\n", xs);
    return 0;
  }
  // The killed process must not have taken one: after one semup(), the
  // value is 1, and the next semdown() passes at once.
  semup(s);
  pid = fork();
  if (pid == 0)
    waiter("kill", s);
  if (!exits_within(pid, 30)) {
    printf("semtest: kill: after the killed waiter left and one semup(), a new semdown() is still %s "
           "after 3 s, want it to pass at once (did the killed waiter take one?)\n",
           statename(procstate(pid)));
    cleanup(pid, s);
    return 0;
  }
  if (!collect(pid))
    return 0;
  printf("semtest: kill ok\n");
  return 1;
}

static int
race(void)
{
  int a = newsem("race", 0), b = newsem("race", 0);
  int p1 = fork();
  if (p1 == 0) {
    for (int i = 0; i < ROUNDS; i++) {
      if (semdown(a) != 0)
        exit(1);
      if (semup(b) != 0)
        exit(2);
    }
    exit(0);
  }
  int p2 = fork();
  if (p2 == 0) {
    for (int i = 0; i < ROUNDS; i++) {
      if (semup(a) != 0)
        exit(2);
      if (semdown(b) != 0)
        exit(1);
    }
    exit(0);
  }
  // Wait for both, up to 30 s. In a correct solution the two can never be
  // asleep at the same time: one of them always has its turn. If both are
  // SLEEPING at 10 checks in a row, 1 s, a wakeup was lost.
  int both = 0, t;
  for (t = 0; t < 300 && both < 10; t++) {
    int s1 = procstate(p1), s2 = procstate(p2);
    if ((s1 == ZOMBIE || s1 == -1) && (s2 == ZOMBIE || s2 == -1))
      break;
    both = (s1 == SLEEPING && s2 == SLEEPING) ? both + 1 : 0;
    pause(1);
  }
  if (both >= 10 || t >= 300) {
    if (both >= 10)
      printf("semtest: race: both processes sleep in semdown() and nothing wakes them: a lost wakeup\n");
    else
      printf("semtest: race: %d rounds not done after 30 s (the processes are %s and %s)\n", ROUNDS,
             statename(procstate(p1)), statename(procstate(p2)));
    kill(p1);
    kill(p2);
    for (int i = 0; i < 4; i++) {
      semup(a);
      semup(b);
    }
    if (exits_within(p1, 20) && exits_within(p2, 20)) {
      wait(0);
      wait(0);
    }
    return 0;
  }
  // Both have exited. Neither printed anything (two processes printing at
  // once mix their characters): the exit status says what went wrong.
  int bad = 0;
  for (int i = 0; i < 2; i++) {
    int xs = 0;
    wait(&xs);
    if (xs == 1 || (xs != 0 && bad == 0))
      bad = xs; // a semdown() error first
  }
  if (bad != 0) {
    printf("semtest: race: %s returned an error, want 0\n", bad == 1 ? "semdown()" : "semup()");
    return 0;
  }
  printf("semtest: race ok\n");
  return 1;
}

int
main(int argc, char *argv[])
{
  char *names[] = {"count", "sleep", "kill", "race"};
  int (*tests[])(void) = {count, sleeptest, killtest, race};

  if (argc < 2) {
    for (int i = 0; i < 4; i++)
      if (!tests[i]())
        exit(1);
    exit(0);
  }
  for (int i = 0; i < 4; i++)
    if (strcmp(argv[1], names[i]) == 0)
      exit(tests[i]() ? 0 : 1);
  printf("semtest: usage: semtest [count|sleep|kill|race]\n");
  exit(1);
}
