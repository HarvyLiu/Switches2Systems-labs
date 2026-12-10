/*
 * tests/test_debounce.c: tests debounce.c on your own computer (not on the
 * board), built with the sanitizers. make test-debounce runs it
 * (checkpoint 2).
 *
 * Each test plays BTN0's edges and the 10 ms ticks in time order, as the
 * board would: debounce_edge() at every edge, debounce_tick() at every tick
 * (a tick at the time of an edge comes after it), with BTN0's level at
 * that moment. It compares the ticks that found a press with the ones that
 * should. Each check prints PASS or FAIL; the exit status is the number of
 * FAILs.
 */
#include <stdio.h>
#include "../debounce.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* One edge: the time (us) and BTN0's level after it (0 = pressed). */
struct edge { uint64_t t; uint32_t level; };

#define TICK 10000u
#define MAXP 8

/* Play the edges and the ticks from `from` to `to` (us, a multiple of
 * TICK). Board times are 32 bits, so they are passed on modulo 2^32.
 * want[] are the tick times that should find a press. */
static void run(const char *topic, const char *what, uint64_t from, uint64_t to,
                const struct edge *e, int n, const uint64_t *want, int nwant) {
  struct debounce d;
  uint32_t level = 1;
  uint64_t got[MAXP];
  int ngot = 0, extra = 0;
  debounce_init(&d, (uint32_t)from, level);
  int i = 0;
  for (uint64_t t = from; t <= to; t += TICK) {
    while (i < n && e[i].t <= t) {
      level = e[i].level;
      debounce_edge(&d, (uint32_t)e[i].t);
      i++;
    }
    if (debounce_tick(&d, (uint32_t)t, level)) {
      if (ngot < MAXP) got[ngot++] = t;
      else extra++;
    }
  }
  char msg[1200], list[300] = "";
  int ok = ngot == nwant && extra == 0;
  for (int k = 0; ok && k < nwant; k++) ok = got[k] == want[k];
  size_t len = 0;
  for (int k = 0; k < ngot && len < sizeof list - 40; k++)
    len += (size_t)snprintf(list + len, sizeof list - len, "%s%llu", k ? ", " : "", (unsigned long long)got[k]);
  if (ok) {
    snprintf(msg, sizeof msg, "%s: %d %s%s%s%s", what, nwant, nwant == 1 ? "press" : "presses",
             nwant ? ", found by the tick at " : "", list, nwant ? " us" : "");
  } else {
    char wl[300] = "";
    size_t wlen = 0;
    for (int k = 0; k < nwant; k++)
      wlen += (size_t)snprintf(wl + wlen, sizeof wl - wlen, "%s%llu", k ? ", " : "", (unsigned long long)want[k]);
    if (ngot == nwant && extra == 0)   /* the right count at the wrong ticks */
      snprintf(msg, sizeof msg, "%s: %d %s, but found by the %s at %s us, not at %s us. A press counts at the first tick that finds BTN0 at 0, a new settled level, after QUIET_US (20 ms) with no edge",
               what, ngot, ngot == 1 ? "press" : "presses", ngot == 1 ? "tick" : "ticks", list, wl);
    else
      snprintf(msg, sizeof msg, "%s: %d %s%s%s%s%s, not %d%s%s%s", what, ngot + extra, ngot + extra == 1 ? "press" : "presses",
               ngot ? " (found by the ticks at " : "", list, extra ? ", ..." : "", ngot ? " us)" : "",
               nwant, nwant ? " (at " : "", nwant ? wl : "", nwant ? " us)" : "");
  }
  check(ok, topic, msg);
}

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

int main(void) {
  /* A clean press: it has settled 20 ms after its edge. */
  {
    struct edge e[] = { { 1000000, 0 }, { 1300000, 1 } };
    uint64_t w[] = { 1020000 };
    run("press", "a clean press at 1,000,000 us, let go at 1,300,000", 0, 1500000, e, N(e), w, N(w));
  }
  /* Just under 20 ms of quiet is not enough. */
  {
    struct edge e[] = { { 1000005, 0 }, { 1300000, 1 } };
    uint64_t w[] = { 1030000 };
    run("press", "a clean press at 1,000,005 us: at 1,020,000 it has been quiet 19,995 us only", 0, 1500000, e, N(e), w, N(w));
  }
  /* A press that bounces: the quiet time starts again at its last edge. */
  {
    struct edge e[] = { { 500000, 0 }, { 500300, 1 }, { 500700, 0 }, { 501500, 1 }, { 502100, 0 }, { 800000, 1 } };
    uint64_t w[] = { 530000 };
    run("bounce", "a press at 500,000 us that bounces until 502,100", 0, 1000000, e, N(e), w, N(w));
  }
  /* The release bounces too, through 0: no press. */
  {
    struct edge e[] = { { 500000, 0 }, { 800000, 1 }, { 800400, 0 }, { 801200, 1 }, { 801900, 0 }, { 802600, 1 } };
    uint64_t w[] = { 520000 };
    run("bounce", "a press at 500,000 us, let go at 800,000 with 2.6 ms of bounce", 0, 1000000, e, N(e), w, N(w));
  }
  /* A long press: one press, however long BTN0 is held, and the bounce of
   * its release is no press. */
  {
    struct edge e[] = { { 3500000, 0 }, { 3500500, 1 }, { 3501100, 0 },
                        { 6500000, 1 }, { 6500200, 0 }, { 6500900, 1 }, { 6501700, 0 }, { 6502300, 1 } };
    uint64_t w[] = { 3530000 };
    run("long", "BTN0 held 3 s from 3,500,000 us, with bounce at both ends", 3000000, 7000000, e, N(e), w, N(w));
  }
  /* Edges that go on for a while: the press counts 20 ms after the last. */
  {
    struct edge e[] = { { 1000000, 0 }, { 1015000, 1 }, { 1030000, 0 }, { 1045000, 1 }, { 1060000, 0 }, { 1400000, 1 } };
    uint64_t w[] = { 1080000 };
    run("quiet", "edges every 15 ms from 1,000,000 to 1,060,000 us, then pressed", 0, 1500000, e, N(e), w, N(w));
  }
  /* A glitch shorter than the quiet time settles back at 1: no press. */
  {
    struct edge e[] = { { 2000000, 0 }, { 2005000, 1 } };
    run("quiet", "BTN0 at 0 for only 5 ms, from 2,000,000 us", 1900000, 2200000, e, N(e), 0, 0);
  }
  /* Two real presses, 500 ms apart, both bouncing. */
  {
    struct edge e[] = { { 6000000, 0 }, { 6000600, 1 }, { 6001000, 0 }, { 6200000, 1 }, { 6200800, 0 }, { 6201300, 1 },
                        { 6500000, 0 }, { 6500400, 1 }, { 6500900, 0 }, { 6700000, 1 } };
    uint64_t w[] = { 6030000, 6530000 };
    run("double", "presses at 6,000,000 and 6,500,000 us, each bouncing", 5900000, 7000000, e, N(e), w, N(w));
  }
  /* The board timer wraps around after 2^32 us (about 71.6 minutes). */
  {
    struct edge e[] = { { 4294963200u, 0 }, { 4294963900u, 1 }, { 4294964500u, 0 }, { 4295200000u, 1 } };
    uint64_t w[] = { 4294990000u };
    run("wrap", "a press 4,096 us before the timer wraps to 0, counted 22,704 us after it", 4294900000u, 4295300000u, e, N(e), w, N(w));
  }

  if (failed == 0)
    printf("PASS  debounce: all debounce.c tests pass\n");
  return failed;
}
