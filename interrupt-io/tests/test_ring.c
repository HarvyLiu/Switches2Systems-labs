/*
 * tests/test_ring.c: tests ring.c on your own computer (not on the board),
 * built with the sanitizers. make test runs it. ring.c is Part 19's, given
 * complete: these tests are Part 19's too, kept so a change to it is caught.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include <string.h>
#include "../ring.h"

static int failed;

static void check(int ok, const char *what) {
  printf("%s  ring: %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) failed++;
}

int main(void) {
  struct ring r;
  memset(&r, 0, sizeof r);

  check(ring_get(&r) == -1, "an empty ring gives -1");

  int ok = ring_put(&r, 'h') == 1 && ring_put(&r, 'i') == 1;
  int a = ring_get(&r), b = ring_get(&r);
  check(ok && a == 'h' && b == 'i', "keys come out in the order they went in (h, then i)");
  check(ring_get(&r) == -1, "after taking every key, the ring is empty again");

  /* Many keys, a few at a time: head and tail wrap around the end. */
  int order = 1, inrange = 1;
  for (int i = 0; i < 100; i++) {
    ring_put(&r, (uint8_t)i);
    ring_put(&r, (uint8_t)(i + 100));
    if (ring_get(&r) != i || ring_get(&r) != i + 100) order = 0;
    if (r.head >= RING_SIZE || r.tail >= RING_SIZE) inrange = 0;
  }
  check(order, "200 keys, two at a time, all come back in order (the indexes wrap)");
  check(inrange, "head and tail stay between 0 and RING_SIZE - 1");

  /* Fill it. */
  memset(&r, 0, sizeof r);
  int stored = 0;
  for (int i = 0; i < 20; i++) stored += ring_put(&r, (uint8_t)('a' + i));
  char msg[80];
  snprintf(msg, sizeof msg, "20 keys into an empty ring: %d stored, want %d", stored, RING_SIZE - 1);
  check(stored == RING_SIZE - 1, msg);
  int first = ring_get(&r);
  check(first == 'a', "when the ring is full, the new key is dropped, not the oldest");
  check(ring_put(&r, '!') == 1, "after one ring_get, there is room for one key again");
  int last = 0, n = 0, c;
  while ((c = ring_get(&r)) != -1) { last = c; n++; }
  check(n == RING_SIZE - 1 && last == '!', "the 15 keys come out, '!' last");

  return failed;
}
