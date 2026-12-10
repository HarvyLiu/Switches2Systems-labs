/* heapvar.c: the same experiment as samevar.c, with an int on the heap.
 * The parent sets *p to 100 before the fork. TODO (Exercise 3): make the
 * child store 200 through p and print its line, in the same shape as the
 * parent's, before it ends:
 *     child:  p = 0x..., *p = 200
 * The parent part is done. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
  int *p = malloc(sizeof *p);
  if (p == NULL) {
    perror("malloc");
    return 1;
  }
  *p = 100;
  fflush(stdout);
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
    free(p);
    return 1;
  }
  if (pid == 0) { /* the child */
    /* TODO: store 200 through p, then print the child's line. */
    free(p);
    return 0;
  }
  waitpid(pid, NULL, 0);
  printf("parent: p = %p, *p = %d\n", (void *)p, *p);
  free(p);
  return 0;
}
