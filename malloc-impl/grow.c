/* grow.c: a program that leans on realloc, calloc and strdup (given).
   Checkpoint 4 links it with your replace.c, like hello.c. */
#include "arena.h"
#include "myalloc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void replace_report(void); /* in replace.c */

int main(void) {
  /* An array that doubles when it is full, as in the vector project. */
  size_t n = 0, cap = 0;
  int *v = NULL;
  for (int i = 0; i < 100000; i++) {
    if (n == cap) {
      cap = cap ? 2 * cap : 4;
      int *w = realloc(v, cap * sizeof *v);
      if (w == NULL) {
        perror("realloc");
        return 1;
      }
      v = w;
    }
    v[n++] = i;
  }
  long long sum = 0;
  for (size_t i = 0; i < n; i++) sum += v[i];
  printf("sum of 0..99999: %lld\n", sum);

  /* 1000 short strings (strdup calls malloc inside the C library), freed
     in a different order. */
  enum { WORDS = 1000 };
  char **words = calloc(WORDS, sizeof *words);
  char buf[32];
  for (int i = 0; i < WORDS; i++) {
    snprintf(buf, sizeof buf, "word %d", i);
    words[i] = strdup(buf);
  }
  int good = 0;
  for (int i = 0; i < WORDS; i++) {
    snprintf(buf, sizeof buf, "word %d", i);
    good += strcmp(words[i], buf) == 0;
  }
  printf("strings intact: %d of %d\n", good, WORDS);
  for (int i = 0; i < WORDS; i += 2) free(words[i]);
  for (int i = 1; i < WORDS; i += 2) free(words[i]);
  free(words);
  free(v);
  /* Everything is free again (but printf's buffer): the array (524288
     bytes) and its smaller earlier copies took about 1 MiB together, so
     600000 bytes fit without growing the heap. */
  char *top = arena_hi();
  char *again = malloc(600000);
  printf("600000 bytes after free, heap grew: %s\n", arena_hi() != top ? "yes" : "no");
  free(again);
  printf("my_check: %d problems\n", my_check());
  fflush(stdout);
  replace_report();
  return 0;
}
