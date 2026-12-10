/* replace.c: malloc, free, calloc and realloc for a whole program, from
   your myalloc.c (checkpoint 4). The call log is given; the four
   functions at the end are yours. */
#include "myalloc.h"
#include <stddef.h>
#include <string.h>
#include <unistd.h>

/* ---- The call log (given) ----
   Remembers the first 32 calls, and counts them all, without calling
   malloc: the log must not use what it watches. */
enum { LOG = 32 };
static char what[LOG];
static size_t sizes[LOG];
static int calls;

/* Notes one call: c is 'm', 'f', 'c' or 'r'; n is the size asked for. */
__attribute__((unused)) static void note(char c, size_t n) {
  if (calls < LOG) {
    what[calls] = c;
    sizes[calls] = n;
  }
  calls++;
}

static void put_num(size_t n) {
  char buf[24];
  int i = 23;
  buf[i] = 0;
  do {
    buf[--i] = (char)('0' + n % 10);
    n /= 10;
  } while (n);
  write(2, buf + i, strlen(buf + i));
}

/* Prints the log to stderr with write(2) only (printf could call malloc):
   "calls: m20 r200 f (3 in all)". */
void replace_report(void) {
  write(2, "calls:", 6);
  for (int i = 0; i < calls && i < LOG; i++) {
    write(2, " ", 1);
    write(2, &what[i], 1);
    if (what[i] != 'f') put_num(sizes[i]);
  }
  write(2, " (", 2);
  put_num((size_t)calls);
  write(2, " in all)\n", 9);
}

/* ---- Yours: the four functions glibc needs (checkpoint 4) ----
   Write malloc, free, calloc and realloc here, with exactly the C
   library's signatures (man 3 malloc). Each one notes the call, then
   calls your my_ function and returns what it returns:
     malloc(size)          note('m', size)
     free(p)               note('f', 0), but only when p is not NULL
     calloc(count, size)   note('c', count * size)
     realloc(p, size)      note('r', size)
   Until they exist, the programs use the C library's malloc, and the log
   stays empty. */
