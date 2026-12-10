// Course demo program (chapter "Sleep and Wakeup"): a read from an empty
// pipe sleeps until a write to the pipe wakes it.
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int fds[2];
  char buf[16];

  if (pipe(fds) < 0) {
    printf("pipewait: pipe() failed\n");
    exit(1);
  }
  int pid = fork();
  if (pid == 0) {
    // The child writes, half a second later.
    close(fds[0]);
    pause(5);
    write(fds[1], "hello", 5);
    exit(0);
  }
  close(fds[1]);
  int n = read(fds[0], buf, sizeof(buf) - 1); // the pipe is still empty
  if (n < 0)
    n = 0;
  buf[n] = 0;
  printf("pipewait: read %d bytes: %s\n", n, buf);
  wait(0);
  exit(0);
}
