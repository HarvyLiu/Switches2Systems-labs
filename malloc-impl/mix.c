/* mix.c: our own sbrk calls in the same process as the C library's malloc
   (given; for the chapter). Build it with -D_DEFAULT_SOURCE. It worked in
   the course's runs; nothing documents that it must. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { N = 3000 };
static char *blocks[N];

int main(void) {
  char *brk0 = sbrk(0);
  char *p = malloc(100);
  char *brk1 = sbrk(0);
  printf("the C library's first malloc(100) moved the break by %td bytes\n", brk1 - brk0);
  char *mine = sbrk(4096);
  memset(mine, 0xab, 4096);
  printf("our sbrk(4096) starts %td bytes above the first break\n", mine - brk0);
  int inside = 0;
  for (int i = 0; i < N; i++) {
    blocks[i] = malloc(100);
    if (blocks[i] + 100 > mine && blocks[i] < mine + 4096) inside++;
    memset(blocks[i], i & 0xff, 100);
  }
  printf("after %d more malloc(100): the break is %td bytes above the first\n", N, (char *)sbrk(0) - brk0);
  printf("blocks of the C library inside our 4096 bytes: %d\n", inside);
  for (int i = 0; i < N; i++) free(blocks[i]);
  free(p);
  int intact = 1;
  for (int i = 0; i < 4096; i++)
    if ((unsigned char)mine[i] != 0xab) intact = 0;
  printf("our 4096 bytes intact: %s\n", intact ? "yes" : "no");
  return 0;
}
