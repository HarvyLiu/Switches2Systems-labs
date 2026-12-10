/* me.c: a process asks the operating system who it is. */
#include <stdio.h>
#include <unistd.h>

int main(void) {
  pid_t me = getpid();      /* my own process ID */
  pid_t parent = getppid(); /* the process ID of the one that started me */
  printf("my pid is %d, my parent is %d\n", (int)me, (int)parent);
  return 0;
}
