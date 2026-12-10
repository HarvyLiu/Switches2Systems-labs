/*
 * tests/test_score.c: tests score.c (checkpoint 3) and frame.c (given,
 * finished) on your own computer, built with the sanitizers. make
 * test-score runs it.
 *
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include <string.h>
#include "../score.h"
#include "../frame.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* The line as C would write it, with \n spelled out. */
static void show(char *out, size_t size, const char *s) {
  size_t n = 0;
  for (; *s && n + 3 < size; s++) {
    if (*s == '\n') { out[n++] = '\\'; out[n++] = 'n'; }
    else out[n++] = *s;
  }
  out[n] = '\0';
}

static void line(uint32_t round, uint32_t last, uint32_t best, uint32_t ev, const char *want, const char *what) {
  struct game g;
  game_init(&g, 0);
  g.round = round;
  g.last = last;
  g.best = best;
  char buf[SCORE_LINE_MAX + 16];
  memset(buf, '#', sizeof buf);
  uint32_t n = score_line(buf, &g, ev);
  int ok = n == strlen(want) && memchr(buf, '\0', SCORE_LINE_MAX) != NULL && strcmp(buf, want) == 0;
  char got[160] = "(no '\\0' in the first 48 bytes)", w[160], msg[500];
  if (memchr(buf, '\0', SCORE_LINE_MAX)) show(got, sizeof got, buf);
  show(w, sizeof w, want);
  if (ok) snprintf(msg, sizeof msg, "%s: \"%s\"", what, w);
  else snprintf(msg, sizeof msg, "%s: score_line() wrote \"%s\" and returned %u; want \"%s\", %zu (checkpoint 3: score_line and add_dec in score.c)",
                what, got, n, w, strlen(want));
  check(ok, "score_line", msg);
}

int main(void) {
  line(1, 287, 287, EV_TIME, "round 1: 287 ms (best 287 ms)\n", "a time");
  line(2, 287, 287, EV_TOO_SOON, "round 2: too soon\n", "too soon");
  line(4, 287, 287, EV_TOO_SLOW, "round 4: too slow\n", "too slow");
  line(12, 1000, 95, EV_TIME, "round 12: 1000 ms (best 95 ms)\n", "zeros inside a number");
  line(3, 0, 0, EV_TIME, "round 3: 0 ms (best 0 ms)\n", "a time of 0 ms (a press the moment GO began)");
  line(4294967295u, 9999, 9999, EV_TIME, "round 4294967295: 9999 ms (best 9999 ms)\n", "the longest line the game can make");
  line(5, 287, 287, EV_GO, "", "EV_GO has no line");
  line(5, 287, 287, EV_START, "", "EV_START has no line");
  line(5, 287, 287, EV_READY, "", "EV_READY has no line");
  line(5, 287, 287, EV_NONE, "", "EV_NONE has no line");

  /* frame.c (given): the border, the font, the game's screen. */
  static uint8_t fb[FRAME_BYTES];
  frame_clear(fb);
  frame_border(fb);
  int ok = fb[0] == 0xFF && fb[127] == 0xFF && fb[7 * 128] == 0xFF && fb[1023] == 0xFF
        && fb[5] == 0x01 && fb[7 * 128 + 5] == 0x80 && fb[3 * 128 + 5] == 0x00;
  check(ok, "frame", ok ? "the border: rows 0 and 63, columns 0 and 127"
                        : "frame_border() did not draw rows 0 and 63 and columns 0 and 127 (frame.c is given: get it back from the lab)");

  struct game g;
  game_init(&g, 0);
  g.round = 1; g.last = 287; g.best = 251;
  frame_scores(fb, &g, EV_TIME);
  static const uint8_t l_glyph[5] = {0x00, 0x41, 0x7F, 0x40, 0x00}, two[5] = {0x62, 0x51, 0x49, 0x49, 0x46};
  static const uint8_t b_glyph[5] = {0x7F, 0x48, 0x44, 0x44, 0x38};
  ok = memcmp(&fb[2 * 128 + 16], l_glyph, 5) == 0          /* "last 287 ms": 'l' at column 16 */
    && memcmp(&fb[2 * 128 + 16 + 5 * 6], two, 5) == 0       /* '2' is the sixth character */
    && memcmp(&fb[5 * 128 + 16], b_glyph, 5) == 0          /* "best 251 ms" in page 5 */
    && memcmp(&fb[5 * 128 + 16 + 5 * 6], two, 5) == 0
    && fb[2 * 128 + 16 + 11 * 6] == 0 && fb[0] == 0xFF;
  check(ok, "frame", ok ? "the game's screen: \"last 287 ms\" in page 2 and \"best 251 ms\" in page 5, from column 16"
                        : "frame_scores() did not draw \"last 287 ms\" and \"best 251 ms\" (frame.c is given: get it back from the lab)");

  frame_clear(fb);
  uint32_t end = frame_text(fb, 7, 125, "88");
  ok = end == 137 && fb[7 * 128 + 125] == 0x36 && fb[7 * 128 + 127] == 0x49;
  check(ok, "frame", ok ? "text past column 127 is cut off, not written past the buffer"
                        : "frame_text() at column 125 did not cut its text off at column 127");
  return failed;
}
