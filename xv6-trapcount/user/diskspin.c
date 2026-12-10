// Course test program (lab xv6-trapcount): diskspin starts a child that
// writes a small file to the disk and deletes it. Meanwhile the parent
// computes in user space until the clock has ticked 5 times (it asks
// uptime() after every million additions), then waits for the child.
// Neither prints anything; the kernel prints a traps line for each, the
// child's first.
#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int
main(void)
{
  int pid = fork();
  if (pid < 0)
    exit(1);
  if (pid == 0) {
    static char buf[1024];
    int fd = open("diskspin.tmp", O_CREATE | O_WRONLY);
    if (fd < 0)
      exit(1);
    for (int i = 0; i < 4; i++)
      write(fd, buf, sizeof(buf));
    close(fd);
    unlink("diskspin.tmp");
    exit(0);
  }
  volatile uint64 sum = 0;
  int start = uptime();
  while (uptime() - start < 5)
    for (uint64 i = 0; i < 1000000; i++)
      sum += i;
  wait(0);
  exit(0);
}
