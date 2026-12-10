/*
 * tests/test_debounce.c: tests debounce.c on your own computer (not on the
 * board), built with the sanitizers. make test runs it.
 *
 * Each test is a list of BTN0's contact changes (the edges, each with the
 * level after it: 1 = pressed) and a timer tick every 10 ms. The test plays
 * them in time order, as the board would: debounce_edge() at each edge,
 * debounce_tick() at each tick with the level at that moment. An edge at
 * the same time as a tick comes first. Each check prints PASS or FAIL; the
 * exit status is the number of FAILs.
 */
#include <stdio.h>
#include "../debounce.h"

#define TICK 10000u

static int failed;
static int anybad;   /* debounce_tick returned something other than 0 or 1 */

static void check(int ok, const char *what) {
  printf("%s  debounce: %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) failed++;
}

struct edge {
  uint64_t t;   /* us from the test's start (it may pass the timer's wrap) */
  int level;    /* the level after the edge: 1 = pressed */
};

/* The result of one play: how many presses, and the board time (the low
 * 32 bits) of the ticks that counted them. */
struct result {
  int n;
  uint32_t at[8];
  int bad;      /* debounce_tick returned something other than 0 or 1 */
};

/* Plays edges e[0..ne-1] and ticks at first, first + TICK, ... (ntick of
 * them). base is added to every time and the sum cut to 32 bits, as
 * MTIME_LO would show it. */
static struct result play(const struct edge *e, int ne, uint64_t first, int ntick, uint64_t base) {
  struct debounce d;
  struct result r = {0};
  debounce_init(&d);
  int i = 0, level = 0;
  for (int k = 0; k < ntick; k++) {
    uint64_t t = first + (uint64_t)k * TICK;
    while (i < ne && e[i].t <= t) {
      debounce_edge(&d, (uint32_t)(base + e[i].t));
      level = e[i].level;
      i++;
    }
    uint32_t got = debounce_tick(&d, (uint32_t)(base + t), (uint32_t)level);
    if (got > 1) r.bad = anybad = 1;
    if (got) {
      if (r.n < 8) r.at[r.n] = (uint32_t)(base + t);
      r.n++;
    }
  }
  return r;
}

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

int main(void) {
  char msg[300];
  struct result r;

  /* 1. Nothing happens: BTN0 stays up for 100 ms. */
  r = play(NULL, 0, TICK, 10, 0);
  snprintf(msg, sizeof msg, "10 ticks with BTN0 up and no edge count nothing: got %d, want 0", r.n);
  check(r.n == 0 && !r.bad, msg);

  /* 2. A glitch: down for 3 ms, across the tick at 30 ms. */
  static const struct edge glitch[] = { { 28000, 1 }, { 31000, 0 } };
  r = play(glitch, N(glitch), TICK, 10, 0);
  snprintf(msg, sizeof msg, "a 3 ms glitch across a tick (BTN0 down at 28 ms, up at 31 ms) is not a press: got %d, want 0", r.n);
  check(r.n == 0 && !r.bad, msg);

  /* 3-4. A press that bounces: down at 29 ms, bounces until 30.5 ms, held. */
  static const struct edge bounce[] = { { 29000, 1 }, { 29400, 0 }, { 29700, 1 }, { 30100, 0 }, { 30500, 1 } };
  r = play(bounce, N(bounce), TICK, 20, 0);
  snprintf(msg, sizeof msg, "a press that bounces (down at 29 ms, 5 edges until 30.5 ms, then held) counts once: got %d, want 1", r.n);
  check(r.n == 1 && !r.bad, msg);
  if (r.n == 0)
    snprintf(msg, sizeof msg, "that press counts at the first tick 10 ms or more after its last edge (the tick at 50 ms): got no press");
  else
    snprintf(msg, sizeof msg, "that press counts at the first tick 10 ms or more after its last edge (the tick at 50 ms): got the tick at %u ms", (unsigned)(r.at[0] / 1000));
  check(r.n >= 1 && r.at[0] == 50000, msg);

  /* 5. The release bounces too. */
  static const struct edge release[] = { { 29000, 1 }, { 29400, 0 }, { 29700, 1 },
                                         { 180000, 0 }, { 180600, 1 }, { 181000, 0 }, { 182300, 1 }, { 182900, 0 } };
  r = play(release, N(release), TICK, 30, 0);
  snprintf(msg, sizeof msg, "a press whose release bounces (5 edges from 180 ms) counts once, not again at the release: got %d, want 1", r.n);
  check(r.n == 1 && !r.bad, msg);

  /* 6. The quiet time is at least QUIET_US: exactly 10 ms is enough, 1 us less is not. */
  static const struct edge exact[] = { { 20000, 1 } };
  static const struct edge early[] = { { 20001, 1 } };
  struct result a = play(exact, 1, TICK, 4, 0), b = play(early, 1, TICK, 4, 0);
  snprintf(msg, sizeof msg, "a tick exactly 10 ms after the last edge accepts it, 1 us sooner does not (edge at 20 ms: got %s at 30 ms; edge at 20.001 ms: got %s at 30 ms)",
           a.n == 1 && a.at[0] == 30000 ? "a press" : "no press", b.n >= 1 && b.at[0] == 30000 ? "a press" : "no press");
  check(a.n == 1 && a.at[0] == 30000 && b.n == 1 && b.at[0] == 40000, msg);

  /* 7. A long press: held 2 s. */
  static const struct edge hold[] = { { 25000, 1 }, { 25300, 0 }, { 25900, 1 }, { 2025000, 0 }, { 2025800, 1 }, { 2026100, 0 } };
  r = play(hold, N(hold), TICK, 220, 0);
  snprintf(msg, sizeof msg, "a press held for 2 s counts once: got %d, want 1", r.n);
  check(r.n == 1 && !r.bad, msg);

  /* 8. Three presses, 150 ms each, every one bouncing at both ends. */
  static const struct edge three[] = {
    { 200000, 1 }, { 200500, 0 }, { 201200, 1 }, { 350000, 0 }, { 350400, 1 }, { 351000, 0 },
    { 500000, 1 }, { 500300, 0 }, { 500700, 1 }, { 650000, 0 }, { 652000, 1 }, { 653500, 0 },
    { 800000, 1 }, { 801000, 0 }, { 802500, 1 }, { 950000, 0 }, { 950200, 1 }, { 950600, 0 } };
  r = play(three, N(three), TICK, 110, 0);
  snprintf(msg, sizeof msg, "three bouncing presses count three: got %d, want 3", r.n);
  check(r.n == 3 && !r.bad, msg);

  /* 9. The timer wraps: BTN0 goes down 4.096 ms before MTIME_LO wraps to 0.
   * Ticks come at 0xFFFFF800 (2.048 ms after the edge), then 0x00001F10. */
  static const struct edge wrap[] = { { 2048, 1 } };
  r = play(wrap, 1, 4096, 5, 0xFFFFE800u);
  if (r.n == 0)
    snprintf(msg, sizeof msg, "a press 4.096 ms before the timer wraps (edge at 0xFFFFF000) counts at the tick at 0x00001F10, 10 ms or more after it: got no press");
  else
    snprintf(msg, sizeof msg, "a press 4.096 ms before the timer wraps (edge at 0xFFFFF000) counts at the tick at 0x00001F10, 10 ms or more after it: got %d, first at 0x%08X", r.n, (unsigned)r.at[0]);
  check(r.n == 1 && r.at[0] == 0x00001F10u && !r.bad, msg);

  /* 10. In every play above. */
  check(!anybad, "debounce_tick returns only 0 or 1");
  return failed;
}
