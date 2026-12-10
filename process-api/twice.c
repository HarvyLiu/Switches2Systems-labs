/* twice.c: a printf before fork, and where its text is when fork copies
 * the process. Build with -DFLUSH to send the text out before fork. */
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
  printf("before fork\n");
#ifdef FLUSH
  fflush(stdout);
#endif
  pid_t pid = fork();
  if (pid == 0) {
    printf("child\n");
    return 0;
  }
  waitpid(pid, NULL, 0);
  printf("parent\n");
  return 0;
}
