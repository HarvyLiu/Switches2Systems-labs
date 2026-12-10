/*
 * tests/test_game.c: tests game.c on your own computer (not on the chip),
 * built with the sanitizers. make test-game runs it (checkpoint 1).
 *
 * Each test plays presses and 10 ms ticks into the state machine, as
 * play.c does on the chip, and checks what comes out. The waits come from
 * course_rand (rand.c): with seed 1 its first numbers are 15496 and 24200,
 * so the first two waits are 1000 + 15496 % 2001 = 2489 ms and
 * 1000 + 24200 % 2001 = 1188 ms.
 *
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include "../game.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

static const char *ev_name(uint32_t ev) {
  static const char *names[] = { "EV_NONE", "EV_START", "EV_GO", "EV_TIME", "EV_TOO_SOON", "EV_TOO_SLOW", "EV_READY" };
  return ev < 7 ? names[ev] : "an unknown event";
}

static const char *state_name(uint32_t s) {
  static const char *names[] = { "G_IDLE", "G_WAIT", "G_GO", "G_SHOW" };
  return s < 4 ? names[s] : "an unknown state";
}

/* Ticks every 10 ms from `from` (a multiple of 10) up to `to`; returns the
 * time of the first tick that gives `want` (0 if none does), and stops there. */
static uint32_t tick_until(struct game *g, uint32_t from, uint32_t to, uint32_t want) {
  for (uint32_t t = from; t - from <= to - from; t += 10)
    if (game_tick(g, t) == want) return t;
  return 0;
}

/* A started round: game_init at 0, the first press at 101 with seed 1, so
 * that 101 + 2489 = 2590 is a tick: GO must come at that very tick. */
static uint32_t start(struct game *g) {
  game_init(g, 0);
  return game_press(g, 101, 1);
}

int main(void) {
  char msg[300];
  struct game g;

  /* 1. the first press starts round 1 with the seeded wait */
  uint32_t ev = start(&g);
  int ok = ev == EV_START && g.state == G_WAIT && g.round == 1 && g.wait == 2489 && g.seeded == 1;
  if (ok) snprintf(msg, sizeof msg, "the first press (seed 1, at 101 ms) starts round 1 with a wait of 2489 ms");
  else snprintf(msg, sizeof msg, "game_press() in G_IDLE (seed 1, at 101 ms) gave %s, %s, round %u, wait %u ms; want EV_START, G_WAIT, round 1, wait 2489 ms (checkpoint 1: seed once, then WAIT_MIN_MS + course_rand() %% (WAIT_SPAN_MS + 1))",
                ev_name(ev), state_name(g.state), g.round, g.wait);
  check(ok, "game_press", msg);

  /* 2. LED in WAIT */
  ok = game_leds(&g) == LED_WAIT;
  snprintf(msg, sizeof msg, ok ? "in G_WAIT only the red LED (LED_WAIT) is lit"
                               : "game_leds() in G_WAIT gave %u, want LED_WAIT (1) (checkpoint 1)", game_leds(&g));
  check(ok, "game_leds", msg);

  /* 3. GO at the first tick >= 101 + 2489 = 2590 */
  uint32_t go = tick_until(&g, 110, 4000, EV_GO);
  ok = go == 2590 && g.state == G_GO && g.go == 2590 && game_leds(&g) == LED_GO;
  if (ok) snprintf(msg, sizeof msg, "GO comes at the first tick at least 2489 ms after the start at 101 ms: 2590 ms; then only the green LED (LED_GO)");
  else snprintf(msg, sizeof msg, "game_tick() gave EV_GO at %u ms (0: never), g->go %u, LEDs %u; want 2590 (the first tick with now - entered >= wait), g->go 2590, LED_GO (checkpoint 1)",
                go, g.go, game_leds(&g));
  check(ok, "game_tick", msg);

  /* 4. a press 287 ms after GO */
  ev = game_press(&g, 2877, 99);
  ok = ev == EV_TIME && g.last == 287 && g.best == 287 && g.state == G_SHOW && game_leds(&g) == 0;
  if (ok) snprintf(msg, sizeof msg, "a press that began at 2877 ms is a time of 287 ms, the best so far; SHOW, both LEDs off");
  else snprintf(msg, sizeof msg, "game_press() at 2877 ms in G_GO gave %s, last %u, best %u, %s, LEDs %u; want EV_TIME, 287, 287, G_SHOW, 0 (checkpoint 1)",
                ev_name(ev), g.last, g.best, state_name(g.state), game_leds(&g));
  check(ok, "game_press", msg);

  /* 5. presses in SHOW are ignored; SHOW ends 1500 ms after the press */
  ev = game_press(&g, 3000, 99);
  uint32_t ready = tick_until(&g, 2880, 6000, EV_READY);
  ok = ev == EV_NONE && ready == 4380 && g.state == G_IDLE;
  if (ok) snprintf(msg, sizeof msg, "a press in SHOW is ignored, and SHOW ends at the first tick 1500 ms after the press: 4380 ms");
  else snprintf(msg, sizeof msg, "a press in G_SHOW gave %s (want EV_NONE); EV_READY came at %u ms (want 4380: the first tick with now - entered >= SHOW_MS), then %s (want G_IDLE) (checkpoint 1)",
                ev_name(ev), ready, state_name(g.state));
  check(ok, "game_tick", msg);

  /* 6. round 2: no new seed, the next number from the same sequence */
  ev = game_press(&g, 5000, 1);
  ok = ev == EV_START && g.round == 2 && g.wait == 1188;
  if (ok) snprintf(msg, sizeof msg, "round 2 does not seed again: its wait is course_rand's next number, 1188 ms");
  else snprintf(msg, sizeof msg, "the second round's press gave %s, round %u, wait %u ms; want EV_START, round 2, wait 1188 (checkpoint 1: course_srand only on the game's first press)",
                ev_name(ev), g.round, g.wait);
  check(ok, "game_press", msg);

  /* 7. a press while red is too soon */
  ev = game_press(&g, 5500, 1);
  ok = ev == EV_TOO_SOON && g.state == G_SHOW && g.best == 287;
  if (ok) snprintf(msg, sizeof msg, "a press in WAIT is too soon: SHOW, best still 287 ms");
  else snprintf(msg, sizeof msg, "game_press() in G_WAIT gave %s, %s, best %u; want EV_TOO_SOON, G_SHOW, 287 (checkpoint 1)",
                ev_name(ev), state_name(g.state), g.best);
  check(ok, "game_press", msg);

  /* 8. a better time replaces best; a worse one does not */
  start(&g);
  tick_until(&g, 110, 4000, EV_GO);                    /* GO at 2590 */
  game_press(&g, 2590 + 300, 1);
  tick_until(&g, 2900, 6000, EV_READY);
  game_press(&g, 5000, 1);                             /* round 2: wait 1188 */
  uint32_t go2 = tick_until(&g, 5010, 8000, EV_GO);    /* 5000 + 1188 -> 6190 */
  ev = game_press(&g, go2 + 251, 1);
  uint32_t best2 = g.best;
  tick_until(&g, go2 + 260, go2 + 3000, EV_READY);
  game_press(&g, 9000, 1);
  uint32_t go3 = tick_until(&g, 9010, 13000, EV_GO);
  game_press(&g, go3 + 400, 1);
  ok = go2 == 6190 && ev == EV_TIME && best2 == 251 && g.last == 400 && g.best == 251;
  if (ok) snprintf(msg, sizeof msg, "times 300, 251, 400 ms: best goes 300, 251 and stays 251");
  else snprintf(msg, sizeof msg, "after times 300, 251 and 400 ms (round 2 GO at %u, want 6190), best was %u after the 251 and %u at the end, last %u; want 251, 251, 400 (checkpoint 1: keep the smallest, 0 means none yet)",
                go2, best2, g.best, g.last);
  check(ok, "game_press", msg);

  /* 9. a press that began before GO but settled after is too soon */
  start(&g);
  tick_until(&g, 110, 4000, EV_GO);                    /* GO at 2590 */
  ev = game_press(&g, 2585, 1);
  ok = ev == EV_TOO_SOON && g.state == G_SHOW && g.best == 0;
  if (ok) snprintf(msg, sizeof msg, "a press that began 5 ms before GO (reported after GO) is too soon, not a time");
  else snprintf(msg, sizeof msg, "a press that began at 2585 ms, with GO at 2590, gave %s, last %u, best %u; want EV_TOO_SOON and no time (checkpoint 1: t - g->go read as a signed number is negative)",
                ev_name(ev), g.last, g.best);
  check(ok, "game_press", msg);

  /* 10. too slow exactly 1000 ms after GO */
  start(&g);
  tick_until(&g, 110, 4000, EV_GO);
  uint32_t slow = tick_until(&g, 2600, 5000, EV_TOO_SLOW);
  uint32_t slow_state = g.state, slow_leds = game_leds(&g);
  uint32_t ready2 = tick_until(&g, 3600, 7000, EV_READY);
  ok = slow == 3590 && slow_state == G_SHOW && slow_leds == 0 && ready2 == 5090;
  if (ok) snprintf(msg, sizeof msg, "no press: too slow at 3590 ms, 1000 ms after GO; SHOW ends at 5090 ms, 1500 ms later");
  else snprintf(msg, sizeof msg, "with no press after GO at 2590, EV_TOO_SLOW came at %u ms (0: never), then %s, and EV_READY at %u; want 3590 (now - g->go >= TOO_SLOW_MS), G_SHOW, 5090 (now - entered >= SHOW_MS) (checkpoint 1)",
                slow, state_name(slow_state), ready2);
  check(ok, "game_tick", msg);

  /* 11. ticks in IDLE do nothing; the LEDs are off */
  game_init(&g, 0);
  uint32_t any = 0;
  for (uint32_t t = 10; t <= 5000; t += 10) any |= game_tick(&g, t);
  ok = any == EV_NONE && g.state == G_IDLE && game_leds(&g) == 0;
  snprintf(msg, sizeof msg, ok ? "ticks alone never start a round; LEDs off in IDLE"
                               : "ticks in G_IDLE gave an event or changed the state (state %u, LEDs %u) (checkpoint 1)", g.state, game_leds(&g));
  check(ok, "game_tick", msg);

  /* 12. the clock wraps: GO just before 2^32 ms, the press just after */
  game_init(&g, 0);
  g.state = G_GO;
  g.go = 4294967290u;
  g.entered = g.go;
  ev = game_press(&g, 5u, 1);
  uint32_t wrap_last = g.last;
  game_init(&g, 0);
  g.state = G_GO;
  g.go = 4294967290u;
  g.entered = g.go;
  uint32_t wslow = tick_until(&g, 4294967290u, 2000u, EV_TOO_SLOW);
  ok = ev == EV_TIME && wrap_last == 11 && wslow == 994;
  if (ok) snprintf(msg, sizeof msg, "across the clock's wrap: GO at 4294967290 ms, a press at 5 ms is 11 ms; too slow at 994 ms");
  else snprintf(msg, sizeof msg, "GO at 4294967290 ms: a press at 5 ms gave %s, %u ms (want EV_TIME, 11); too slow at %u (want 994) (checkpoint 1: subtract times, never compare them)",
                ev_name(ev), wrap_last, wslow);
  check(ok, "game_tick", msg);

  /* 13. the WAIT and SHOW deadlines across the wrap: entered at 4294967000,
   * so the ticks after the wrap are 4, 14, 24, ... The wait 2489 ends at the
   * first tick with now - entered >= 2489: 2194 (2194 + 296 = 2490). SHOW
   * ends at 1204 (1204 + 296 = 1500). Comparing now >= entered + wait
   * would end both at the very first tick, since entered + wait wraps. */
  game_init(&g, 0);
  g.state = G_WAIT;
  g.entered = 4294967000u;
  g.wait = 2489;
  uint32_t wgo = tick_until(&g, 4294967000u, 5000u, EV_GO);
  uint32_t wgo_go = g.go;
  game_init(&g, 0);
  g.state = G_SHOW;
  g.entered = 4294967000u;
  uint32_t wready = tick_until(&g, 4294967000u, 5000u, EV_READY);
  ok = wgo == 2194 && wgo_go == 2194 && wready == 1204;
  if (ok) snprintf(msg, sizeof msg, "across the clock's wrap: WAIT entered at 4294967000 ms with a wait of 2489 ends at 2194 ms; SHOW ends at 1204 ms");
  else snprintf(msg, sizeof msg, "entered at 4294967000 ms: a wait of 2489 gave EV_GO at %u ms, go %u (want 2194, 2194); SHOW gave EV_READY at %u (want 1204) (checkpoint 1: subtract times, never compare them)",
                wgo, wgo_go, wready);
  check(ok, "game_tick", msg);

  return failed;
}
