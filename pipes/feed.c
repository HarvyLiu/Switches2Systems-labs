/* feed: the pipe example from the xv6 book (section 1.3), with a wait.
 * The parent writes three lines into a pipe; a child runs wc -l with its
 * standard input reading from the pipe.
 *
 *   ./feed         the parent closes its write end after writing
 *   ./feed keep    the parent forgets to: try it with  timeout 5 ./feed keep */
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  int keep = argc > 1 && strcmp(argv[1], "keep") == 0;
  int p[2];
  if (pipe(p) < 0) {
    perror("pipe");
    return 1;
  }
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
    return 1;
  }
  if (pid == 0) {    /* the child */
    close(0);        /* 0 is now the lowest free number */
    dup(p[0]);       /* so the copy of the read end gets 0 */
    close(p[0]);
    close(p[1]);
    execlp("wc", "wc", "-l", (char *)NULL);
    perror("wc");
    return 127;
  }
  close(p[0]);       /* the parent only writes */
  const char *text = "one\ntwo\nthree\n";
  write(p[1], text, strlen(text));
  if (!keep) close(p[1]);
  fprintf(stderr, "parent: waiting for wc\n");
  int status;
  waitpid(pid, &status, 0);
  fprintf(stderr, "parent: wc exited with %d\n", WEXITSTATUS(status));
  return 0;
}
