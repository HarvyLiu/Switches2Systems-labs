// Course test program: ppidtest checks the getppid() system call
// (checkpoint 1); make test runs it. It prints one line that
// starts with "ppidtest: ".

#include "kernel/types.h"
#include "kernel/syscall.h"
#include "user/user.h"

#ifndef SYS_getppid

int
main(void)
{
  printf("ppidtest: no SYS_getppid in kernel/syscall.h yet\n");
  exit(1);
}

#else

int
main(void)
{
  int me = getpid();
  int fds[2];
  if (pipe(fds) < 0) {
    printf("ppidtest: pipe failed\n");
    exit(1);
  }
  int pid = fork();
  if (pid < 0) {
    printf("ppidtest: fork failed\n");
    exit(1);
  }
  if (pid == 0) {
    // The child: its parent is the process that forked it.
    int got = getppid();
    write(fds[1], &got, sizeof(got));
    exit(0);
  }
  int got = -1;
  read(fds[0], &got, sizeof(got));
  wait(0);
  if (got != me) {
    printf("ppidtest: the child's getppid() gave %d, want %d (its parent's pid)\n", got, me);
    exit(1);
  }
  // And the shell that started us is our own parent: not us, not 0.
  int pp = getppid();
  if (pp == me || pp <= 0) {
    printf("ppidtest: getppid() in ppidtest gave %d (ppidtest is pid %d)\n", pp, me);
    exit(1);
  }
  printf("ppidtest: ok\n");
  exit(0);
}

#endif
