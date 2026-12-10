/*
 * tests/test_debounce.c: tests debounce.c on your own computer (not on the
 * board), built with the sanitizers. make test runs it.
 *
 * Each test feeds the filter a list of samples, one character per sample:
 * '1' = pressed, '0' = released, as the program reads them about once a
 * millisecond. Each check prints PASS or FAIL; the exit status is the
 * number of FAILs.
 */
#include <stdio.h>
#include <string.h>
#include "../debounce.h"

static int failed;

static void check(int ok, const char *what) {
  printf("%s  debounce: %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) failed++;
}

/* Builds a sample list: add(s, "1010") appends those samples, run(s, '1', 20)
 * appends 20 pressed samples. */
static char buf[2048];

static void start(void) { buf[0] = '\0'; }

static void add(const char *s) { strncat(buf, s, sizeof buf - strlen(buf) - 1); }

static void run(char c, int n) {
  size_t len = strlen(buf);
  for (int i = 0; i < n && len + 1 < sizeof buf; i++) buf[len++] = c;
  buf[len] = '\0';
}

/* Feeds buf to a fresh filter. Returns the number of presses; *first gets
 * the index of the sample (from 0) where the first press was accepted, or
 * -1 if there was none. */
static int presses(int *first) {
  struct debounce d;
  debounce_init(&d);
  int n = 0;
  if (first) *first = -1;
  for (int i = 0; buf[i]; i++) {
    uint32_t got = debounce_step(&d, buf[i] == '1');
    if (got > 1) {
      printf("FAIL  debounce: debounce_step returned %u at sample %d; it should return 0 or 1\n", (unsigned)got, i);
      failed++;
      return -1;
    }
    if (got) {
      if (n == 0 && first) *first = i;
      n++;
    }
  }
  return n;
}

int main(void) {
  char msg[200];
  int n, first;

  start(); run('0', 5); run('1', 20); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "a clean press (20 pressed samples) counts once: got %d, want 1", n);
  check(n == 1, msg);

  start(); run('0', 5); add("1010"); run('1', 20); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "a press that bounces (1 0 1 0, then 20 pressed samples) counts once: got %d, want 1", n);
  check(n == 1, msg);

  start(); run('0', 5); run('1', 20); add("0101"); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "a release that bounces (0 1 0 1, then 20 released samples) does not count again: got %d, want 1", n);
  check(n == 1, msg);

  start(); run('0', 5); run('1', 20);
  n = presses(&first);
  if (first < 0) snprintf(msg, sizeof msg, "a press counts on its 10th pressed sample in a row (sample 14 here): got no press, want sample 14");
  else if (n > 1) snprintf(msg, sizeof msg, "a press counts on its 10th pressed sample in a row (sample 14 here), once: got %d presses, want 1", n);
  else snprintf(msg, sizeof msg, "a press counts on its 10th pressed sample in a row (sample 14 here): got sample %d, want 14", first);
  check(n == 1 && first == 14, msg);

  start(); run('0', 5); run('1', 9); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "9 pressed samples in a row are not a press yet: got %d, want 0", n);
  check(n == 0, msg);

  start(); run('0', 5); run('1', 9); add("0"); run('1', 9); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "a released sample starts the count again (9 pressed, 1 released, 9 pressed): got %d, want 0", n);
  check(n == 0, msg);

  start(); run('0', 5); run('1', 20); run('0', 9); run('1', 20); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "a release needs 10 released samples in a row too (pressed, 9 released, pressed): got %d, want 1", n);
  check(n == 1, msg);

  start(); run('0', 5); run('1', 20); run('0', 10); run('1', 20); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "after 10 released samples, the next press counts again: got %d, want 2", n);
  check(n == 2, msg);

  start(); run('0', 5); add("10"); run('1', 1000); add("0101"); run('0', 20);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "a long press (1000 pressed samples, bouncing at both ends) counts once: got %d, want 1", n);
  check(n == 1, msg);

  start();
  for (int i = 0; i < 3; i++) { run('0', 30); add("1101"); run('1', 40); add("0010"); }
  run('0', 30);
  n = presses(NULL);
  snprintf(msg, sizeof msg, "three presses that bounce at both ends count 3: got %d, want 3", n);
  check(n == 3, msg);

  return failed;
}
