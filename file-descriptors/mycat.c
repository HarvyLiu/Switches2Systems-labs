/* mycat: a tiny cat built on open, read, write and close.
 *
 *   ./mycat            copy standard input to standard output
 *   ./mycat a b ...    copy each file to standard output, in order
 *
 * A file that cannot be opened gets a message on standard error, and mycat
 * goes on with the next one. The exit status is 1 if anything went wrong.
 */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#define BUFSIZE 4096

/* Write all n bytes of buf to fd. write may take fewer bytes than it was
   given, so keep calling it with the rest. Return 0, or -1 if write fails. */
static int write_all(int fd, const char *buf, size_t n) {
  size_t done = 0;
  while (done < n) {
    ssize_t put = write(fd, buf + done, n - done);
    if (put == -1) return -1;
    done += (size_t)put;
  }
  return 0;
}

/* Copy everything from descriptor fd to standard output (descriptor 1).
   Return 0 when read reports the end of the input, or -1 if a read or a
   write fails. */
static int copy(int fd) {
  /* TODO (checkpoint 2): read up to BUFSIZE bytes at a time into a buffer.
     read returns how many bytes it got, which can be fewer than you asked
     for: write exactly that many with write_all. Stop when read returns 0.
     Return -1 if read returns -1 or write_all fails. */
  (void)fd;
  return 0;
}

int main(int argc, char *argv[]) {
  if (argc == 1) {
    if (copy(0) == -1) {
      perror("mycat");
      return 1;
    }
    return 0;
  }
  int status = 0;
  for (int i = 1; i < argc; i++) {
    /* TODO (checkpoint 3): open argv[i] for reading. If open fails, print
       the reason with perror(argv[i]), set status to 1 and go on to the next
       file. Otherwise copy it (if copy fails, perror(argv[i]) and set
       status to 1 too), then close the descriptor. */
  }
  return status;
}
