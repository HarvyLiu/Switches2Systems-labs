/* pipedemo: one process makes a pipe, writes into one end and reads from
 * the other. Then it closes the write end and reads again. */
#include <stdio.h>
#include <unistd.h>

int main(void) {
  int p[2];
  if (pipe(p) < 0) {
    perror("pipe");
    return 1;
  }
  printf("p[0] = %d (read end), p[1] = %d (write end)\n", p[0], p[1]);

  ssize_t put = write(p[1], "hello\n", 6);
  printf("write to p[1] returned %zd\n", put);

  char buf[100];
  ssize_t got = read(p[0], buf, sizeof buf);
  printf("read from p[0] asked for %zu, returned %zd: %.*s", sizeof buf, got, (int)got, buf);

  close(p[1]); /* the only write end */
  got = read(p[0], buf, sizeof buf);
  printf("after close(p[1]), read returned %zd\n", got);
  close(p[0]);
  return 0;
}
