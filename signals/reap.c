/* reap: start n children (3 if no number is given) that end at once, and see
   how many of them on_chld reaps. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "sig.h"

int main(int argc, char *argv[]) {
  int n = argc > 1 ? atoi(argv[1]) : 3;
  if (install(SIGCHLD, on_chld) != 0) {
    perror("sigaction");
    return 1;
  }

  /* Hold SIGCHLD back for a second, the way a cleared MIE holds back an
     interrupt, so that every child ends while the signal waits. Without
     this, the same thing happens only when the timing is unlucky. */
  sigset_t chld, old;
  sigemptyset(&chld);
  sigaddset(&chld, SIGCHLD);
  sigprocmask(SIG_BLOCK, &chld, &old);

  for (int i = 0; i < n; i++) {
    pid_t pid = fork();
    if (pid < 0) {
      perror("fork");
      return 1;
    }
    if (pid == 0) {
      _exit(0); /* the child ends at once */
    }
  }
  printf("started %d children, and they all ended while SIGCHLD was held back\n", n);
  sleep(1);

  sigprocmask(SIG_SETMASK, &old, NULL); /* on_chld runs here */
  printf("on_chld ran %d time(s) and reaped %d child(ren)\n", (int)chld_calls, (int)reaped);

  int left = 0;
  while (wait(NULL) > 0) {
    left++;
  }
  printf("still waiting to be reaped: %d\n", left);
  return 0;
}
