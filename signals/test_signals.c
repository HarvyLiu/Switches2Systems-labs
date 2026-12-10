/* test_signals: checks install(), on_int() and on_chld(). Each test runs in
   its own child process, so a signal that kills it cannot stop the others.
   One line per test; exits 1 if any fails. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "sig.h"

static int passed = 0;
static int failed = 0;

/* Run test() in a child. Returns its exit code, or 100 + the signal that
   ended it. */
static int in_child(int (*test)(void)) {
  fflush(stdout);
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
    exit(2);
  }
  if (pid == 0) {
    _exit(test());
  }
  int status;
  if (waitpid(pid, &status, 0) < 0) {
    perror("waitpid");
    exit(2);
  }
  return WIFSIGNALED(status) ? 100 + WTERMSIG(status) : WEXITSTATUS(status);
}

static void check(const char *name, int ok, const char *detail) {
  if (ok) {
    printf("PASS  %s\n", name);
    passed++;
  } else {
    printf("FAIL  %s: %s\n", name, detail);
    failed++;
  }
}

/* Start n children that end at once, while SIGCHLD is blocked, and wait a
   moment so that they have all ended. */
static void children_end_while_blocked(int n, sigset_t *old) {
  sigset_t chld;
  sigemptyset(&chld);
  sigaddset(&chld, SIGCHLD);
  sigprocmask(SIG_BLOCK, &chld, old);
  for (int i = 0; i < n; i++) {
    if (fork() == 0) {
      _exit(0);
    }
  }
  sleep(1);
}

static int t_int_survives(void) {
  if (install(SIGINT, on_int) != 0) {
    return 2;
  }
  raise(SIGINT);
  return got_int == 1 ? 0 : 3;
}

static int t_int_restart(void) {
  if (install(SIGINT, on_int) != 0) {
    return 2;
  }
  struct sigaction now;
  sigaction(SIGINT, NULL, &now);
  if (now.sa_handler != on_int) {
    return 3;
  }
  return (now.sa_flags & SA_RESTART) ? 0 : 4;
}

static int t_install_fails(void) {
  return install(SIGKILL, on_int) == -1 ? 0 : 3;
}

static int t_chld_all(void) {
  if (install(SIGCHLD, on_chld) != 0) {
    return 2;
  }
  sigset_t old;
  children_end_while_blocked(3, &old);
  sigprocmask(SIG_SETMASK, &old, NULL); /* on_chld runs here */
  return 10 + reaped;
}

static int t_chld_errno(void) {
  if (install(SIGCHLD, on_chld) != 0) {
    return 2;
  }
  sigset_t old;
  children_end_while_blocked(1, &old);
  errno = EDOM;
  sigprocmask(SIG_SETMASK, &old, NULL); /* on_chld runs here */
  if (chld_calls == 0) {
    return 3;
  }
  return errno == EDOM ? 0 : 4;
}

int main(void) {
  int r;

  r = in_child(t_int_survives);
  check("SIGINT: on_int runs and the program goes on", r == 0,
        r == 100 + SIGINT ? "the program was killed by SIGINT: install() did not install on_int"
        : r == 3          ? "on_int ran, but got_int is still 0"
                          : "install(SIGINT, on_int) did not return 0");

  r = in_child(t_int_restart);
  check("install: SA_RESTART is set", r == 0,
        r == 3 ? "the handler for SIGINT is not on_int" : r == 4 ? "sa_flags has no SA_RESTART" : "install(SIGINT, on_int) did not return 0");

  r = in_child(t_install_fails);
  check("install: SIGKILL cannot be caught, so it gives -1", r == 0, "install() should return what sigaction returned: -1");

  r = in_child(t_chld_all);
  char detail[80];
  snprintf(detail, sizeof detail, "reaped %d of 3 children", r - 10);
  check("SIGCHLD: three children that end together are all reaped", r == 13,
        r == 10 ? "reaped 0 of 3 children: did on_chld run at all?" : r >= 10 && r < 13 ? detail : "install(SIGCHLD, on_chld) did not return 0");

  r = in_child(t_chld_errno);
  check("SIGCHLD: on_chld leaves errno as it found it", r == 0,
        r == 4 ? "errno changed: the last waitpid set it, so save errno at the start and put it back at the end"
        : r == 3 ? "on_chld never ran"
                 : "install(SIGCHLD, on_chld) did not return 0");

  printf("%d of %d passed\n", passed, passed + failed);
  return failed == 0 ? 0 : 1;
}
