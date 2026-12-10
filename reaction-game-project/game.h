/*
 * game.h: the reaction game as a state machine (the course's own rules).
 * Pure logic: no registers, so tests/test_game.c can test it on your own
 * computer. Times are in milliseconds (now_ms(): it wraps after 2^32 ms,
 * and every time here is used only in a subtraction, so the wrap does no
 * harm).
 *
 *   IDLE  both LEDs off. A press starts a round: WAIT.
 *   WAIT  the red LED is lit for a random wait, WAIT_MIN_MS to
 *         WAIT_MIN_MS + WAIT_SPAN_MS. A press here is "too soon": SHOW.
 *   GO    the green LED is lit. A press gives the reaction time: SHOW.
 *         No press within TOO_SLOW_MS is "too slow": SHOW. A press is
 *         reported only once it has settled, at least 20 ms after it
 *         began (30 ms in the recorded runs), so a press that began in
 *         the last 20 to 30 ms before TOO_SLOW_MS is too slow as well.
 *   SHOW  both LEDs off for SHOW_MS; presses are ignored. Then IDLE.
 *
 * play.c calls game_press() when the debounce reports a press, with the
 * time the press BEGAN (its first edge), and game_tick() every 10 ms.
 */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#define WAIT_MIN_MS  1000u   /* the shortest random wait */
#define WAIT_SPAN_MS 2000u   /* the wait is WAIT_MIN_MS + (0 .. WAIT_SPAN_MS) */
#define TOO_SLOW_MS  1000u   /* no press this long after GO: "too slow" */
#define SHOW_MS      1500u   /* how long a result stays before the next round */

#define LED_WAIT (1u << 0)   /* the red LED: get ready */
#define LED_GO   (1u << 1)   /* the green LED: press now */

enum { G_IDLE, G_WAIT, G_GO, G_SHOW };
enum { EV_NONE, EV_START, EV_GO, EV_TIME, EV_TOO_SOON, EV_TOO_SLOW, EV_READY };

struct game {
  uint32_t state;     /* G_IDLE, G_WAIT, G_GO or G_SHOW */
  uint32_t entered;   /* when this state began (ms) */
  uint32_t wait;      /* this round's random wait (ms) */
  uint32_t go;        /* when GO began (ms) */
  uint32_t last;      /* the last reaction time (ms) */
  uint32_t best;      /* the best reaction time so far (ms); 0: none yet */
  uint32_t round;     /* rounds started so far */
  uint32_t seeded;    /* 1 once course_srand has been called */
};

/* IDLE at time now, no rounds yet, not seeded. */
void game_init(struct game *g, uint32_t now);

/* A press that began at time t (ms). seed is used only by the game's very
 * first press, to seed course_rand. Returns what happened: EV_START,
 * EV_TIME, EV_TOO_SOON, or EV_NONE if the press is ignored. */
uint32_t game_press(struct game *g, uint32_t t, uint32_t seed);

/* A tick at time now (ms), every 10 ms. Returns EV_GO, EV_TOO_SLOW,
 * EV_READY (SHOW is over), or EV_NONE. */
uint32_t game_tick(struct game *g, uint32_t now);

/* Which LEDs are lit in this state: LED_WAIT, LED_GO or 0. */
uint32_t game_leds(const struct game *g);

#endif
