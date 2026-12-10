/* openfds: open some files and print the descriptor numbers open returns. */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void) {
  int a = open("notes.txt", O_RDONLY);
  int b = open("hello.c", O_RDONLY);
  printf("notes.txt is fd %d, hello.c is fd %d\n", a, b);
  close(a);
  int c = open("Makefile", O_RDONLY);
  printf("after close(%d), Makefile is fd %d\n", a, c);
  int d = open("nosuch.txt", O_RDONLY);
  printf("nosuch.txt: open returned %d\n", d);
  if (d == -1) perror("nosuch.txt");
  close(b);
  close(c);
  return 0;
}
