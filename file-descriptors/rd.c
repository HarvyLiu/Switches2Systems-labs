/* rd: read standard input in chunks of 100 bytes and print what each read returned. */
#include <stdio.h>
#include <unistd.h>

int main(void) {
  char buf[100];
  for (;;) {
    ssize_t n = read(0, buf, sizeof buf);
    if (n == -1) {
      perror("read");
      return 1;
    }
    if (n == 0) {
      printf("read returned 0 (end of file)\n");
      return 0;
    }
    printf("read returned %zd\n", n);
  }
}
