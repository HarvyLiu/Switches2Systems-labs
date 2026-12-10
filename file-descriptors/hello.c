/* hello: write one line to descriptor 1 and one to descriptor 2, with no stdio.
   It ignores what write returns, to stay short. mycat.c checks it. */
#include <unistd.h>

int main(void) {
  write(1, "first line\n", 11);
  write(2, "second line\n", 12);
  return 0;
}
