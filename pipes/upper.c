/* upper: copy standard input to standard output, with letters made upper case.
 * It only reads descriptor 0 and writes descriptor 1. Where they lead is
 * up to whoever started it. */
#include <ctype.h>
#include <stdio.h>
#include <unistd.h>

int main(void) {
  char buf[4096];
  for (;;) {
    ssize_t got = read(0, buf, sizeof buf);
    if (got < 0) {
      perror("read");
      return 1;
    }
    if (got == 0) return 0; /* end of file */
    for (ssize_t i = 0; i < got; i++) buf[i] = (char)toupper((unsigned char)buf[i]);
    ssize_t done = 0;
    while (done < got) { /* write can be short too */
      ssize_t put = write(1, buf + done, (size_t)(got - done));
      if (put < 0) {
        perror("write");
        return 1;
      }
      done += put;
    }
  }
}
