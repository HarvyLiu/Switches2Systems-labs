/* status.c: the child exits with the number on the command line, and the
 * parent waits for it and reads its exit status. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  int code = argc > 1 ? atoi(argv[1]) : 0;
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
    return 1;
  }
  if (pid == 0) { /* the child */
    printf("child: pid %d, exiting with %d\n", (int)getpid(), code);
    exit(code);
  }
  int status; /* the parent */
  waitpid(pid, &status, 0);
  if (WIFEXITED(status))
    printf("parent: child %d exited with status %d\n", (int)pid, WEXITSTATUS(status));
  return 0;
}
