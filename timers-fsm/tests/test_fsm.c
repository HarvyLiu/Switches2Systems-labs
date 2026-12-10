/*
 * tests/test_fsm.c: tests timer.c and fsm.c on your own computer (not on
 * the board), built with the sanitizers. make test runs it.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include "../fsm.h"
#include "../timer.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

static const char *const NAME[NUM_STATES] = { "RED", "RED_AMBER", "GREEN", "AMBER" };

/* elapsed(now, start) must be want; the message shows what it was. */
static void check_elapsed(uint32_t now, uint32_t start, uint32_t want, const char *why) {
  char msg[200];
  uint32_t got = elapsed(now, start);
  if (got == want) snprintf(msg, sizeof msg, "elapsed(0x%08X, 0x%08X) is %u (%s)", now, start, want, why);
  else snprintf(msg, sizeof msg, "elapsed(0x%08X, 0x%08X) is %u, not %u (%s)", now, start, got, want, why);
  check(got == want, "elapsed", msg);
}

/* A wait of `us` microseconds that starts at `start`, with the timer read
 * once per microsecond: how many readings until elapsed() says it is over? */
static uint32_t readings_until(uint32_t start, uint32_t us) {
  uint32_t now = start, n = 0;
  while (elapsed(now, start) < us && n < 10u * us + 10u) { now++; n++; }
  return n;
}

/* One row of the table against what it must hold. */
static void check_row(int s, uint32_t lamps, uint32_t time_ms, int next) {
  char msg[200];
  const struct state *r = &fsm[s];
  int ok = r->lamps == lamps && r->time_ms == time_ms && r->next[0] == next && r->next[1] == next;
  if (ok) snprintf(msg, sizeof msg, "%s lights 0x%02X for %u ms, then %s", NAME[s], lamps, time_ms, NAME[next]);
  else if (r->lamps != lamps) snprintf(msg, sizeof msg, "%s lights 0x%02X, not 0x%02X", NAME[s], r->lamps, lamps);
  else if (r->time_ms != time_ms) snprintf(msg, sizeof msg, "%s lasts %u ms, not %u ms", NAME[s], r->time_ms, time_ms);
  else snprintf(msg, sizeof msg, "%s goes on to %s and %s (up and pressed), not %s for both",
                NAME[s], r->next[0] < NUM_STATES ? NAME[r->next[0]] : "no state",
                r->next[1] < NUM_STATES ? NAME[r->next[1]] : "no state", NAME[next]);
  check(ok, "table", msg);
}

int main(void) {
  /* Step 1: elapsed() */
  check_elapsed(1500, 1000, 500, "no wrap");
  check_elapsed(7, 7, 0, "the same reading");
  check_elapsed(0x00000100u, 0xFFFFFF00u, 0x200u, "the timer wrapped around to 0 in between");
  check_elapsed(0x80000010u, 0x7FFFFFF0u, 0x20u, "across 2^31");
  {
    uint32_t n = readings_until(0xFFFFFFF0u, 100);
    char msg[200];
    snprintf(msg, sizeof msg, "a 100 us wait that starts 16 us before the wrap ends after %u readings, not 100", n);
    check(n == 100, "elapsed", n == 100 ? "a 100 us wait that starts 16 us before the wrap ends after 100 readings" : msg);
  }

  /* Step 2: the table */
  check_row(RED, CAR_RED | WALK_GREEN, 2000, RED_AMBER);
  check_row(RED_AMBER, CAR_RED | CAR_AMBER | WALK_RED, 1000, GREEN);
  check_row(AMBER, CAR_AMBER | WALK_RED, 1000, RED);
  check(fsm[GREEN].lamps == (CAR_GREEN | WALK_RED) && fsm[GREEN].time_ms == 10 &&
        fsm[GREEN].next[0] == GREEN && fsm[GREEN].next[1] == AMBER,
        "table", "GREEN is as given: 0x0C for 10 ms, then GREEN (up) or AMBER (pressed)");

  /* Step 3: next_state() reads row s, column pressed */
  int all = 1;
  char msg[200] = "next_state(s, pressed) is fsm[s].next[pressed] for all 4 states and both inputs";
  for (int s = 0; s < NUM_STATES && all; s++) {
    for (uint32_t p = 0; p < 2; p++) {
      uint32_t got = next_state((uint32_t)s, p);
      if (got != fsm[s].next[p]) {
        snprintf(msg, sizeof msg, "next_state(%s, %u) is %s (%u), but row %s, column %u of the table says %s (%u)",
                 NAME[s], p, got < NUM_STATES ? NAME[got] : "no state", got, NAME[s], p,
                 fsm[s].next[p] < NUM_STATES ? NAME[fsm[s].next[p]] : "no state", fsm[s].next[p]);
        all = 0;
        break;
      }
    }
  }
  check(all, "next", msg);

  /* Steps 2 and 3 together: the Part 4 sequence */
  uint32_t s = RED;
  s = next_state(s, 0); int a = s == RED_AMBER;
  s = next_state(s, 0); int b = s == GREEN;
  s = next_state(s, 0); int c = s == GREEN;
  check(a && b && c, "next", "button up: RED, RED_AMBER, GREEN, and GREEN stays");
  s = next_state(GREEN, 1); a = s == AMBER;
  s = next_state(s, 0); b = s == RED;
  s = next_state(s, 1); c = s == RED_AMBER;
  check(a && b && c, "next", "pressed in GREEN: AMBER, RED, RED_AMBER (a press in RED changes nothing)");
  return failed;
}
