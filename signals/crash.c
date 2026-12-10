/* crash: write through a null pointer, and let the kernel answer. */
#include <stdio.h>

int main(void) {
  int *p = NULL;
  printf("about to write through a null pointer\n");
  *p = 42;
  printf("never printed\n");
  return 0;
}
