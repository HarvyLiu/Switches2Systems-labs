/* samevar.c: after fork, the child stores 200 in the global value and
 * prints its address and value. The parent waits for the child to end,
 * then prints its own. */
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int value = 100; /* a global: it lives in the data section */

int main(void) {
  fflush(stdout); /* nothing waiting in the buffer for the child to copy */
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
    return 1;
  }
  if (pid == 0) { /* the child */
    value = 200;
    printf("child:  &value = %p, value = %d\n", (void *)&value, value);
    return 0;
  }
  waitpid(pid, NULL, 0); /* the parent: let the child finish first */
  printf("parent: &value = %p, value = %d\n", (void *)&value, value);
  return 0;
}
