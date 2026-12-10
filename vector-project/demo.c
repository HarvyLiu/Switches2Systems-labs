/* demo: push the numbers 1 to 20 and print a line each time the Vec grows. */
#include <stdio.h>
#include "vec.h"

int main(void) {
  Vec *v = vec_new();
  if (v == NULL) return 1;
  size_t last_cap = v->cap;
  printf("start: len=%zu cap=%zu\n", v->len, v->cap);
  for (int i = 1; i <= 20; i++) {
    if (vec_push(v, i) != 0) {
      printf("push %d failed\n", i);
      vec_free(v);
      return 1;
    }
    if (v->cap != last_cap) {
      printf("push %2d: len=%zu cap=%zu (grew)\n", i, v->len, v->cap);
      last_cap = v->cap;
    }
  }
  long sum = 0;
  for (size_t i = 0; i < v->len; i++) sum += v->data[i];
  printf("sum of %zu items = %ld\n", v->len, sum);
  vec_free(v);
  return 0;
}
