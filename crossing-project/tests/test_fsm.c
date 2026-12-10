/*
 * tests/test_fsm.c: tests fsm.c on your own computer (not on the board),
 * built with the sanitizers. make test-fsm runs it (checkpoint 1).
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include "../fsm.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

static const char *const NAME[NUM_STATES] = { "RED", "RED_AMBER", "GREEN", "AMBER" };

static const char *name(uint32_t s) {
  return s < NUM_STATES ? NAME[s] : "no state";
}

/* Tick until the state changes, at most `max` ticks. Returns the number of
 * ticks it took (max + 1 if it never changed); *ret1 is how many ticks
 * returned 1. */
static uint32_t ticks_to_change(struct crossing *c, uint32_t max, uint32_t *ret1) {
  uint32_t s = c->state;
  *ret1 = 0;
  for (uint32_t n = 1; n <= max; n++) {
    if (crossing_tick(c)) (*ret1)++;
    if (c->state != s) return n;
  }
  return max + 1;
}

/* The state each one comes from in the cycle. */
static const uint32_t PREV[NUM_STATES] = { [RED] = AMBER, [RED_AMBER] = RED, [GREEN] = RED_AMBER, [AMBER] = GREEN };

/* From the state before `to` in the cycle, the state must change to `to`
 * after exactly `want` ticks, with changed set and entered moved on. */
static void check_step(struct crossing *c, uint32_t to, uint32_t want, const char *topic, const char *why) {
  char msg[300];
  char w[200] = "";
  if (why[0]) snprintf(w, sizeof w, " (%s)", why);
  uint32_t from = PREV[to], ret1;
  if (c->state != from) {
    /* An earlier step went wrong: say so, not "RED should go on to RED". */
    snprintf(msg, sizeof msg, "the light should be %s here, and it is %s: an earlier step went wrong, so %s to %s is not tested",
             name(from), name(c->state), name(from), name(to));
    check(0, topic, msg);
    return;
  }
  c->changed = 0;
  uint32_t start = c->now;
  uint32_t n = ticks_to_change(c, want + 1000, &ret1);
  if (n > want + 1000)
    snprintf(msg, sizeof msg, "%s did not change in %u ticks; it should go on to %s after %u%s",
             name(from), want + 1000, name(to), want, w);
  else if (c->state != to)
    snprintf(msg, sizeof msg, "%s went on to %s, not %s%s", name(from), name(c->state), name(to), w);
  else if (n != want)
    snprintf(msg, sizeof msg, "%s went on to %s after %u ticks, not %u%s", name(from), name(to), n, want, w);
  else if (ret1 != 1)
    snprintf(msg, sizeof msg, "%s went on to %s after %u ticks, but crossing_tick() returned 1 %u times, not once", name(from), name(to), n, ret1);
  else if (!c->changed)
    snprintf(msg, sizeof msg, "%s went on to %s, but changed is 0: main would not log it", name(from), name(to));
  else if (c->entered != start + want)
    snprintf(msg, sizeof msg, "%s went on to %s at tick %u, but entered is %u, not %u", name(from), name(to), c->now, c->entered, start + want);
  else
    snprintf(msg, sizeof msg, "%s goes on to %s after %u %s%s", name(from), name(to), want, want == 1 ? "tick" : "ticks", w);
  int ok = c->state == to && n == want && ret1 == 1 && c->changed && c->entered == start + want;
  check(ok, topic, msg);
}

/* The light must be GREEN and stay GREEN for n more ticks, every tick
 * returning 0 and leaving changed as it was (only main clears it). */
static void check_stays(struct crossing *c, uint32_t n, const char *topic, const char *why) {
  char msg[300];
  uint32_t s = c->state, ret1;
  if (s != GREEN) {
    snprintf(msg, sizeof msg, "the light should be GREEN here, and it is %s (%s)", name(s), why);
    check(0, topic, msg);
    return;
  }
  c->changed = 1;
  uint32_t got = ticks_to_change(c, n, &ret1);
  if (got <= n)
    snprintf(msg, sizeof msg, "GREEN went on to %s after %u more ticks; it should stay (%s)", name(c->state), got, why);
  else if (ret1 != 0)
    snprintf(msg, sizeof msg, "GREEN stayed, but crossing_tick() returned 1 %u times (it returns 1 only for a change)", ret1);
  else if (c->changed != 1)
    snprintf(msg, sizeof msg, "GREEN stayed, but crossing_tick() set changed to 0: only main clears it");
  else
    snprintf(msg, sizeof msg, "GREEN stays for %u more ticks (%s)", n, why);
  check(got > n && ret1 == 0 && c->changed == 1, topic, msg);
}

static void check_request(const struct crossing *c, uint32_t want, const char *topic, const char *when) {
  char msg[300];
  if (c->request == want) snprintf(msg, sizeof msg, "%s, request is %u", when, want);
  else snprintf(msg, sizeof msg, "%s, request is %u, not %u", when, c->request, want);
  check(c->request == want, topic, msg);
}

int main(void) {
  struct crossing c;

  /* crossing_start() is given */
  crossing_start(&c);
  check(c.state == RED && c.now == 0 && c.entered == 0 && c.request == 0 && c.presses == 0 && c.changed == 1,
        "start", "crossing_start: RED at tick 0, no request, no presses, changed 1");

  /* The light with nobody pressing */
  check_step(&c, RED_AMBER, 200, "tick", "the people cross for 2 s");
  check_step(&c, GREEN, 100, "tick", "red and amber for 1 s");
  check_stays(&c, 1000, "tick", "green with nobody waiting");

  /* A press in the minimum green: amber when the 200 ticks are up */
  crossing_start(&c);
  for (int i = 0; i < 350; i++) crossing_tick(&c);   /* green from tick 300: 50 ticks of green */
  check(c.state == GREEN, "press", c.state == GREEN ? "350 ticks after the start, the light is GREEN" : "350 ticks after the start, the light is not GREEN");
  crossing_press(&c);
  check(c.presses == 1, "press", c.presses == 1 ? "crossing_press counts the press: presses is 1" : "after crossing_press, presses is not 1");
  check_request(&c, 1, "press", "after a press in green");
  check_step(&c, AMBER, 150, "latch", "a press in the minimum green waits until its 200 ticks are up");
  check_request(&c, 1, "latch", "in amber");
  check_step(&c, RED, 100, "latch", "amber for 1 s");
  check_request(&c, 0, "latch", "once the walk begins");
  check_step(&c, RED_AMBER, 200, "latch", "");
  check_step(&c, GREEN, 100, "latch", "");
  check_stays(&c, 1000, "latch", "the request was served: no second walk");

  /* A press after the minimum green: amber on the next tick */
  crossing_press(&c);
  check_step(&c, AMBER, 1, "latch", "green has lasted more than 200 ticks, so a request ends it on the next tick");

  /* A press while the people cross: remembered for the next cycle */
  crossing_start(&c);
  for (int i = 0; i < 50; i++) crossing_tick(&c);
  crossing_press(&c);
  check_request(&c, 1, "latch", "after a press in red (the people are crossing)");
  check_step(&c, RED_AMBER, 150, "latch", "");
  check_request(&c, 1, "latch", "in red and amber");
  check_step(&c, GREEN, 100, "latch", "");
  check_step(&c, AMBER, 200, "latch", "a press in red is remembered: green lasts its 200 ticks, then amber");

  /* A press in amber: the walk that is coming serves it */
  crossing_press(&c);
  check(c.presses == 2, "press", c.presses == 2 ? "a second press: presses is 2" : "after a second press, presses is not 2");
  check_step(&c, RED, 100, "latch", "");
  check_request(&c, 0, "latch", "after a press in amber, once the walk begins");
  check_step(&c, RED_AMBER, 200, "latch", "");
  check_step(&c, GREEN, 100, "latch", "");
  check_stays(&c, 1000, "latch", "a press in amber is served by the walk right after it");

  /* The tick count wraps around */
  crossing_start(&c);
  c.now = 0xFFFFFFA0u;
  c.entered = 0xFFFFFFA0u;
  check_step(&c, RED_AMBER, 200, "wrap", "from tick 0xFFFFFFA0, 96 ticks before the count wraps to 0: now - entered still counts 200");

  if (failed == 0)
    printf("PASS  fsm: all fsm.c tests pass\n");
  return failed;
}
