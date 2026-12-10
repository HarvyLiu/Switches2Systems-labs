/*
 * tests/test_log.c: tests log.c on your own computer (not on the board),
 * built with the sanitizers. make test-log runs it (checkpoint 3). Every
 * line is written into a buffer of exactly LOG_MAX bytes on the heap, so
 * AddressSanitizer stops the test if log_line() writes past its end.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../log.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* A string with \r and \n written as they are in C, for a message. */
static void shown(char *out, size_t size, const char *s, size_t len) {
  size_t n = 0;
  out[n++] = '"';
  for (size_t i = 0; i < len && n + 4 < size; i++) {
    if (s[i] == '\r') { out[n++] = '\\'; out[n++] = 'r'; }
    else if (s[i] == '\n') { out[n++] = '\\'; out[n++] = 'n'; }
    else if (s[i] == 0) { out[n++] = '\\'; out[n++] = '0'; }
    else out[n++] = s[i];
  }
  out[n++] = '"';
  out[n] = 0;
}

static void check_line(uint32_t ms, const char *name, uint32_t presses, const char *want) {
  char *buf = malloc(LOG_MAX);
  memset(buf, '#', LOG_MAX);
  uint32_t len = log_line(buf, ms, name, presses);
  size_t wl = strlen(want);
  char w[200], g[200], msg[600];
  shown(w, sizeof w, want, wl);
  int ok = len == wl && memcmp(buf, want, wl) == 0 && buf[wl] == 0;
  if (ok) {
    snprintf(msg, sizeof msg, "log_line(%u, \"%s\", %u) writes %s", ms, name, presses, w);
  } else if (len < LOG_MAX && memcmp(buf, want, wl < len ? wl : len) == 0 && len == wl && buf[wl] != 0) {
    snprintf(msg, sizeof msg, "log_line(%u, \"%s\", %u) writes %s but no 0 byte after it", ms, name, presses, w);
  } else {
    size_t gl = len < LOG_MAX ? len : LOG_MAX;
    shown(g, sizeof g, buf, gl);
    snprintf(msg, sizeof msg, "log_line(%u, \"%s\", %u) writes %s (returns %u), not %s (%zu)", ms, name, presses, g, len, w, wl);
  }
  check(ok, "log", msg);
  free(buf);
}

int main(void) {
  check_line(0, "cars red, people cross", 0, "0 ms: cars red, people cross, presses 0\r\n");
  check_line(2000, "cars red and amber", 1, "2000 ms: cars red and amber, presses 1\r\n");
  check_line(3000, "cars green", 10, "3000 ms: cars green, presses 10\r\n");
  check_line(105070, "cars amber", 207, "105070 ms: cars amber, presses 207\r\n");
  check_line(4294967290u, "cars red, people cross", 4294967295u,
             "4294967290 ms: cars red, people cross, presses 4294967295\r\n");

  if (failed == 0)
    printf("PASS  log: all log.c tests pass\n");
  return failed;
}
