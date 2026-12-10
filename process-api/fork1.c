/* fork1.c: one call to fork, and the code after it. */
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
  printf("before fork: pid %d\n", (int)getpid());
  pid_t pid = fork();
  printf("after fork: pid %d, fork returned %d\n", (int)getpid(), (int)pid);
  wait(NULL); /* the parent waits for its child to finish (see wait, below) */
  return 0;
}
