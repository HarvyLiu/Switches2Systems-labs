/*
 * memtest.c: checks memset, memcpy, memmove and memcmp from mem.c on your
 * emulator. It prints one line per failed check and a summary, and main
 * returns the number of failed checks (0 when all pass).
 */
#include <stddef.h>
#include "console.h"

void *memset(void *dest, int c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);
int memcmp(const void *a, const void *b, size_t n);

/* n in decimal (n is small and not negative here). */
static void put_num(int n) {
  if (n >= 10) put_num(n / 10);
  put_char((char)('0' + n % 10));
}

static int checks = 0;
static int failures = 0;

static void check(int ok, const char *what) {
  checks++;
  if (!ok) {
    failures++;
    put_str("FAIL ");
    put_str(what);
    put_char('\n');
  }
}

/* Do the first n bytes of buf equal the first n bytes of want? */
static int same(const unsigned char *buf, const char *want, size_t n) {
  for (size_t i = 0; i < n; i++) {
    if (buf[i] != (unsigned char)want[i]) return 0;
  }
  return 1;
}

static void fill(unsigned char *buf, const char *from, size_t n) {
  for (size_t i = 0; i < n; i++) buf[i] = (unsigned char)from[i];
}

int main(void) {
  unsigned char a[10];
  unsigned char b[10];

  fill(a, "abcdefghij", 10);
  check(memset(a + 2, 'x', 5) == a + 2, "memset returns dest");
  check(same(a, "abxxxxxhij", 10), "memset fills exactly n bytes");
  check(memset(a, 'z', 0) == a && same(a, "abxxxxxhij", 10), "memset with n = 0 changes nothing");

  fill(a, "abcdefghij", 10);
  fill(b, "0123456789", 10);
  check(memcpy(b + 1, a, 4) == b + 1, "memcpy returns dest");
  check(same(b, "0abcd56789", 10), "memcpy copies exactly n bytes");
  memcpy(a, a, 10);
  check(same(a, "abcdefghij", 10), "memcpy onto the same bytes changes nothing");

  fill(a, "abcdefghij", 10);
  check(memmove(a + 2, a, 6) == a + 2, "memmove returns dest");
  check(same(a, "ababcdefij", 10), "memmove with dest after src (overlap)");
  fill(a, "abcdefghij", 10);
  memmove(a, a + 2, 6);
  check(same(a, "cdefghghij", 10), "memmove with dest before src (overlap)");

  fill(a, "abcdefghij", 10);
  fill(b, "abcdeFghij", 10);
  check(memcmp(a, b, 5) == 0, "memcmp of equal bytes is 0");
  check(memcmp(a, b, 10) > 0, "memcmp: 'f' after 'F' is positive");
  check(memcmp(b, a, 10) < 0, "memcmp: 'F' before 'f' is negative");
  a[0] = 0x80;
  b[0] = 0x7f;
  check(memcmp(a, b, 1) > 0, "memcmp compares unsigned bytes (0x80 > 0x7f)");

  put_str("memtest: ");
  put_num(checks - failures);
  put_str(" of ");
  put_num(checks);
  put_str(" checks passed\n");
  return failures;
}
