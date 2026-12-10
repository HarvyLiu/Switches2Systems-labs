/*
 * game.c: the reaction game's state machine (game.h). Pure logic: make
 * test-game checks it on your own computer.
 */
#include "game.h"
#include "rand.h"

/* Go to state `state` at time now (ms). */
static void enter(struct game *g, uint32_t state, uint32_t now) {
  g->state = state;
  g->entered = now;
}

void game_init(struct game *g, uint32_t now) {
  enter(g, G_IDLE, now);
  g->wait = 0;
  g->go = 0;
  g->last = 0;
  g->best = 0;
  g->round = 0;
  g->seeded = 0;
}

/*
 * TODO (checkpoint 1): a press that began at time t (ms). A switch on
 * g->state, as in timers-fsm:
 *   - G_IDLE: start a round. On the game's very first press only
 *     (g->seeded is 0), call course_srand(seed) and set g->seeded. Count
 *     the round in g->round, pick this round's wait,
 *     WAIT_MIN_MS + course_rand() % (WAIT_SPAN_MS + 1), and enter G_WAIT
 *     at t. Return EV_START.
 *   - G_WAIT: the LED is still red: enter G_SHOW at t, return EV_TOO_SOON.
 *   - G_GO: if the press began before GO (t - g->go, read as a signed
 *     number, is negative: it only settled after GO), that is too soon as
 *     well. Otherwise g->last = t - g->go; keep the smallest time in
 *     g->best (0 means "none yet"); enter G_SHOW at t and return EV_TIME.
 *   - G_SHOW: ignore the press: return EV_NONE.
 */
uint32_t game_press(struct game *g, uint32_t t, uint32_t seed) {
  (void)g;
  (void)t;
  (void)seed;
  return EV_NONE;
}

/*
 * TODO (checkpoint 1): a tick at time now (ms).
 *   - G_WAIT: once now - g->entered >= g->wait, GO begins: g->go = now,
 *     enter G_GO at now, return EV_GO.
 *   - G_GO: once now - g->go >= TOO_SLOW_MS, enter G_SHOW at now and
 *     return EV_TOO_SLOW.
 *   - G_SHOW: once now - g->entered >= SHOW_MS, enter G_IDLE at now and
 *     return EV_READY.
 *   - otherwise (and G_IDLE always) return EV_NONE.
 */
uint32_t game_tick(struct game *g, uint32_t now) {
  (void)g;
  (void)now;
  return EV_NONE;
}

/*
 * TODO (checkpoint 1): LED_WAIT in G_WAIT, LED_GO in G_GO, 0 otherwise.
 */
uint32_t game_leds(const struct game *g) {
  (void)g;
  return 0;
}
