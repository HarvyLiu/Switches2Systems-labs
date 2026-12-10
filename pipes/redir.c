/* redir: run a command with its standard output sent to a file.
 *
 *   ./redir out.txt echo hello      does what   echo hello > out.txt   does
 *
 * It opens the file, makes descriptor 1 a copy of the new descriptor with
 * dup2, closes the extra one, and then runs the command with execvp. */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  if (argc < 3) {
    fprintf(stderr, "usage: %s file command [args...]\n", argv[0]);
    return 2;
  }
  int fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd < 0) {
    perror(argv[1]);
    return 1;
  }
  fprintf(stderr, "open gave descriptor %d\n", fd);
  if (dup2(fd, 1) < 0) { /* 1 now leads where fd leads */
    perror("dup2");
    return 1;
  }
  close(fd); /* the copy in 1 is enough */
  execvp(argv[2], &argv[2]);
  perror(argv[2]); /* only reached if execvp failed */
  return 127;
}
