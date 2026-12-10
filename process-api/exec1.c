/* exec1.c: the process becomes another program, sh, and keeps its pid. */
#include <stdio.h>
#include <unistd.h>

int main(void) {
  char *args[] = {"sh", "-c", "echo after exec: pid $$", NULL};
  printf("before exec: pid %d\n", (int)getpid());
  execvp(args[0], args);
  perror("execvp"); /* only reached if execvp failed */
  return 1;
}
