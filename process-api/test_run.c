/* test_run: checks run_command(). One line per test; exits 1 if any fails. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "runcmd.h"

static int passed = 0;
static int failed = 0;
static pid_t me;

static void check(const char *name, int got, int want) {
  if (getpid() != me) {
    /* Only a child that went on after a failed execvp gets here. */
    printf("FAIL  %s: a child process is running the tests; after execvp fails, the child must exit(127)\n", name);
    fflush(stdout);
    exit(1);
  }
  if (got == want) {
    printf("PASS  %s\n", name);
    passed++;
  } else {
    printf("FAIL  %s: got %d, want %d\n", name, got, want);
    failed++;
  }
  fflush(stdout);
}

int main(void) {
  me = getpid();

  char *t[] = {"true", NULL};
  check("true gives 0", run_command(t), 0);

  char *f[] = {"false", NULL};
  check("false gives 1", run_command(f), 1);

  char *seven[] = {"sh", "-c", "exit 7", NULL};
  check("sh -c 'exit 7' gives 7", run_command(seven), 7);

  char *big[] = {"sh", "-c", "exit 300", NULL};
  check("sh -c 'exit 300' gives 44 (only 8 bits survive)", run_command(big), 44);

  /* The child writes a file after a short sleep: if run_command waited,
   * the file is there when it returns. */
  unlink("waited.txt");
  char *slow[] = {"sh", "-c", "sleep 0.3; echo done > waited.txt", NULL};
  int s = run_command(slow);
  check("the parent waits for the child", s == 0 && access("waited.txt", F_OK) == 0, 1);
  unlink("waited.txt");

  char *args[] = {"test", "a b", "=", "a b", NULL};
  check("arguments arrive as given", run_command(args), 0);

  char *none[] = {"no-such-program", NULL};
  check("a missing program gives 127", run_command(none), 127);

  printf("%d of %d passed\n", passed, passed + failed);
  return failed == 0 ? 0 : 1;
}
