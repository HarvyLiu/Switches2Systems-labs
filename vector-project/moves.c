/* moves: grow one block with realloc, doubling its size, and report after each
 * step whether the block stayed at its address or moved. Not part of the Vec;
 * it only shows what realloc does. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  size_t size = 16;
  char *p = malloc(size);
  if (p == NULL) return 1;
  for (int step = 1; step <= 8; step++) {
    char *old = p;
    size *= 2;
    p = realloc(p, size);
    if (p == NULL) return 1;
    printf("%5zu bytes: %s\n", size, p == old ? "stayed in place" : "moved");
  }
  free(p);
  return 0;
}
