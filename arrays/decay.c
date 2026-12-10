/* decay: an array passed to a function arrives as a pointer. */
#include <stdio.h>

static int total(int a[], int n) {
  printf("in total: sizeof a = %zu, a = %p\n", sizeof a, (void *)a);
  int sum = 0;
  for (int i = 0; i < n; i++)
    sum += a[i];
  return sum;
}

int main(void) {
  int a[5] = {10, 20, 30, 40, 50};
  printf("in main: sizeof a = %zu, a = %p\n", sizeof a, (void *)a);
  printf("in main: a + 1 = %p\n", (void *)(a + 1));
  int t = total(a, 5);
  printf("total = %d\n", t);
  return 0;
}
