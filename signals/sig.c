/* sig.c: install a handler, catch Ctrl-C, reap children. You write this file. */
#include <errno.h>
#include <stddef.h>
#include <sys/wait.h>

#include "sig.h"

volatile sig_atomic_t got_int = 0;
volatile sig_atomic_t chld_calls = 0;
volatile sig_atomic_t reaped = 0;

/* Checkpoint 2. Make handler run when signo arrives, with sigaction:
     - a struct sigaction sa;
     - sa.sa_handler = handler;
     - sigemptyset(&sa.sa_mask);  (block no other signal while it runs)
     - sa.sa_flags = SA_RESTART;  (restart a read or wait it interrupted)
     - return what sigaction(signo, &sa, NULL) returns: 0, or -1. */
int install(int signo, void (*handler)(int)) {
  (void)signo;
  (void)handler;
  return 0; /* TODO: install it */
}

/* Checkpoint 2. Runs when Ctrl-C arrives. Set got_int to 1, nothing else:
   main sees the flag and stops cleanly. */
void on_int(int signo) {
  (void)signo;
  /* TODO */
}

/* Checkpoint 3. Runs when a child has ended. This version reaps one child
   per call. The chapter shows why that is not enough; then reap every child
   that has ended, and leave errno as you found it. */
void on_chld(int signo) {
  (void)signo;
  chld_calls++;
  if (waitpid(-1, NULL, WNOHANG) > 0) {
    reaped++;
  }
}
