/* sizes: print how many bytes each type takes on this computer. */
#include <stddef.h>
#include <stdio.h>

int main(void) {
  printf("char       %zu\n", sizeof(char));
  printf("short      %zu\n", sizeof(short));
  printf("int        %zu\n", sizeof(int));
  printf("long       %zu\n", sizeof(long));
  printf("long long  %zu\n", sizeof(long long));
  printf("int *      %zu\n", sizeof(int *));
  printf("size_t     %zu\n", sizeof(size_t));
  return 0;
}
