/* stale: keep a pointer to an item, push more items, then read through the
 * pointer. Is the block still where it was? */
#include <stdio.h>
#include "vec.h"

int main(void) {
  Vec *v = vec_new();
  if (v == NULL) return 1;
  vec_push(v, 42);
  int *first = &v->data[0];
  for (int i = 0; i < 20; i++) vec_push(v, i);
  printf("first = %d\n", *first);
  vec_free(v);
  return 0;
}
