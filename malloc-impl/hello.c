/* hello.c: a small program that uses printf, malloc, realloc and free
   (given). Checkpoint 4 links it with your replace.c, so every malloc in
   it, and in the C library under it, is yours. */
#include "arena.h"
#include "myalloc.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void replace_report(void); /* in replace.c */

int main(void) {
  replace_report(); /* the calls before main */
  printf("hello %d\n", 42);
  char *s = malloc(20);
  strcpy(s, "own malloc");
  char *t = realloc(s, 200);
  uintptr_t a = (uintptr_t)t;
  int ours = a >= (uintptr_t)arena_lo() && a < (uintptr_t)arena_hi();
  printf("%s, from our heap: %s, 16-aligned: %s\n", t, ours ? "yes" : "no",
         a % 16 == 0 ? "yes" : "no");
  free(t);
  printf("my_check: %d problems\n", my_check());
  fflush(stdout);
  replace_report(); /* every call so far */
  return 0;
}
