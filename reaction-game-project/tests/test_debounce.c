/*
 * tests/test_debounce.c: tests debounce.c on your own computer (not on the
 * chip), built with the sanitizers. make test-debounce runs it
 * (checkpoint 2).
 *
 * Each test plays the button's edges and the 10 ms ticks in time order, as
 * the chip would: debounce_edge() at every edge, debounce_tick() at every
 * tick (a tick at the time of an edge comes after it), with the button's
 * level at that moment. It compares the presses found (the tick that found
 * each one, and the time it says the press began) with the ones it should
 * find. Each check prints PASS or FAIL; the exit status is the number of
 * FAILs.
 */
#include <stdio.h>
#include "../debounce.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* One edge: the time (ms) and the button's level after it (0 = pressed). */
struct edge { uint64_t t; uint32_t level; };
/* One press: the tick that found it, and the time it began. */
struct press { uint64_t tick; uint64_t began; };

#define TICK 10u
#define MAXP 8

/* Play the edges and the ticks from `from` to `to` (ms, ticks every 10 ms).
 * Times on the chip are 32 bits, so they are passed on modulo 2^32. */
static void run(const char *what, const char *hint, uint64_t from, uint64_t to,
                const struct edge *e, int n, const struct press *want, int nwant) {
  struct debounce d;
  uint32_t level = 1;
  struct press got[MAXP];
  int ngot = 0, extra = 0;
  debounce_init(&d, (uint32_t)from, level);
  int i = 0;
  for (uint64_t t = from; t <= to; t += TICK) {
    while (i < n && e[i].t <= t) {
      level = e[i].level;
      debounce_edge(&d, (uint32_t)e[i].t);
      i++;
    }
    uint32_t began = 0xDEADBEEFu;
    if (debounce_tick(&d, (uint32_t)t, level, &began)) {
      if (ngot < MAXP) { got[ngot].tick = (uint32_t)t; got[ngot].began = began; ngot++; }
      else extra++;
    }
  }
  int ok = ngot == nwant && extra == 0;
  for (int k = 0; ok && k < nwant; k++)
    ok = got[k].tick == (uint32_t)want[k].tick && got[k].began == (uint32_t)want[k].began;
  char list[400] = "", msg[900];
  size_t len = 0;
  for (int k = 0; k < ngot && len < sizeof list - 60; k++)
    len += (size_t)snprintf(list + len, sizeof list - len, "%sfound at %llu ms, began %llu ms", k ? "; " : "",
                            (unsigned long long)got[k].tick, (unsigned long long)got[k].began);
  if (ok) snprintf(msg, sizeof msg, "%s: %s", what, ngot ? list : "no press");
  else snprintf(msg, sizeof msg, "%s: got %s; %s (checkpoint 2: %s)", what, ngot ? list : "no press", hint,
                "debounce_edge() keeps the first edge of each burst in d->first_edge");
  check(ok, "debounce", msg);
}

int main(void) {
  /* 1. Wokwi-like bounce: five edges in 5 ms, settled pressed. */
  {
    const struct edge e[] = { {500, 0}, {501, 1}, {502, 0}, {504, 1}, {505, 0} };
    const struct press w[] = { {530, 500} };
    run("a press bouncing from 500 to 505 ms is found at the 530 ms tick and began at 500 ms",
        "want one press, found at 530 ms, began 500 ms", 0, 700, e, 5, w, 1);
  }
  /* 2. press, release, press again: each press has its own first edge. */
  {
    const struct edge e[] = { {500, 0}, {502, 1}, {503, 0},
                              {800, 1}, {801, 0}, {803, 1},
                              {1200, 0}, {1201, 1}, {1202, 0} };
    const struct press w[] = { {530, 500}, {1230, 1200} };
    run("press at 500, release at 800, press at 1200 ms: two presses, began 500 and 1200 ms",
        "want found at 530, began 500; found at 1230, began 1200", 0, 1500, e, 9, w, 2);
  }
  /* 3. a slow bounce: edges 15 ms apart, never quiet for 20 ms, from 2000 to 2060 ms. */
  {
    const struct edge e[] = { {2000, 0}, {2015, 1}, {2030, 0}, {2045, 1}, {2060, 0} };
    const struct press w[] = { {2080, 2000} };
    run("edges every 15 ms from 2000 to 2060 ms are one burst: found at 2080, began 2000 ms",
        "want found at 2080, began 2000 (an edge starts a new burst only after QUIET_MS with no edge)", 1900, 2300, e, 5, w, 1);
  }
  /* 4. a press with no bounce at all. */
  {
    const struct edge e[] = { {700, 0} };
    const struct press w[] = { {720, 700} };
    run("one clean edge at 700 ms: found at the 720 ms tick, began 700 ms",
        "want found at 720, began 700", 0, 900, e, 1, w, 1);
  }
  /* 5. across the clock's wrap: the burst starts 6 ms before 2^32 ms. */
  {
    const struct edge e[] = { {4294967290ull, 0}, {4294967292ull, 1}, {4294967294ull, 0} };
    const struct press w[] = { {4294967296ull + 24, 4294967290ull} };
    run("a burst from 4294967290 ms across the wrap: found at 24 ms, began 4294967290 ms",
        "want found at 24, began 4294967290 (now - d->last_edge is right across the wrap)",
        4294967200ull, 4294967296ull + 200, e, 3, w, 1);
  }
  return failed;
}
