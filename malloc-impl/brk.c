/* brk.c: move the program break with sbrk and use the new bytes (given;
   for the chapter). Build it with the course's usual flags, then again
   with -D_DEFAULT_SOURCE, and compare. */
#include <stdio.h>
#include <unistd.h>

int main(void) {
  char *before = sbrk(0); /* the program break now */
  char *p = sbrk(4096);   /* move it up by 4096 bytes */
  char *after = sbrk(0);
  printf("sbrk(4096) returned the old break: %s\n", p == before ? "yes" : "no");
  printf("the break moved up by %td bytes\n", after - before);
  p[0] = 'x'; /* use the first new byte */
  printf("stored a byte at the old break\n");
  return 0;
}
