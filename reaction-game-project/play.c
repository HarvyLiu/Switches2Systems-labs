/*
 * play.c: one pass of the game's main loop (play.h). main.c calls
 * play_step() over and over; make test-play checks it on your own
 * computer, with stand-ins for the chip's functions.
 */
#include "play.h"
#include "score.h"

void play_init(struct play *p, uint32_t now) {
  game_init(&p->g, now);
  p->ticks_seen = 0;
}

void play_step(struct play *p, struct shared *s) {
  /*
   * TODO (checkpoint 4): feed the watchdog (wdt_feed), here and only here.
   * The tick handler would feed it just as often, but it runs even when
   * this loop is stuck, and then the watchdog would never see the hang.
   */

  /*
   * TODO (checkpoint 4): the handler can change *s between any two of the
   * lines below. Take the press with interrupts off, as interrupt-io did:
   * irq_off() before reading s->press, and irq_on() after clearing it.
   */
  uint32_t press = s->press;
  uint32_t began = s->began;
  uint32_t settled = s->settled;
  uint32_t ticks = s->ticks;
  s->press = 0;

  uint32_t ev = EV_NONE;
  if (press) {
    put_str("press: began ");
    put_dec(began);
    put_str(" ms, settled ");
    put_dec(settled);
    put_str(" ms\n");
    ev = game_press(&p->g, began, now_us());   /* the seed, if it is the first press: the time in us */
    if (ev == EV_START) {
      put_str("round ");
      put_dec(p->g.round);
      put_str(": wait ");
      put_dec(p->g.wait);
      put_str(" ms\n");
    }
  } else if (ticks != p->ticks_seen) {          /* a new 10 ms tick */
    p->ticks_seen = ticks;
    ev = game_tick(&p->g, now_ms());
    if (ev == EV_GO) put_str("GO\n");
  }

  leds_set(game_leds(&p->g));
  char line[SCORE_LINE_MAX];
  if (score_line(line, &p->g, ev) > 0) {
    put_str(line);
    screen_show(&p->g, ev);
  }
}
