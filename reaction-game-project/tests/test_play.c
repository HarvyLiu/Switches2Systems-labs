/*
 * tests/test_play.c: tests play_step() (play.c, checkpoint 4) on your own
 * computer, built with the sanitizers. make test-play runs it.
 *
 * play.c calls the chip's functions by name: irq_off, irq_on, wdt_feed,
 * now_ms, now_us, leds_set, put_str, put_dec and screen_show. On the chip
 * the linker takes them from board.c, uart0.c, systimer.c and screen.c;
 * here it takes the stand-ins below, which only count and record. Two of
 * them also play the interrupt handler at the worst moments:
 *   - irq_off() can put a new press in s just before interrupts go off;
 *   - irq_on() can put a new press in s just after they come back on.
 * A play_step that takes the press with interrupts off sees the first one
 * at once and keeps the second for its next pass.
 *
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include <string.h>
#include "../play.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

static struct shared S;
static int irq_is_on = 1, offs, ons, feeds;
static int press_before_off;     /* 1: the "handler" leaves a press just before irq_off */
static int press_after_on;       /* 1: the "handler" leaves a press just after irq_on */
static int pending_at_on = -1;   /* s->press when interrupts came back on */
static char out[4096];

void irq_off(void) {
  if (irq_is_on && press_before_off) {
    S.press = 1; S.began = 777; S.settled = 797;
    press_before_off = 0;
  }
  irq_is_on = 0;
  offs++;
}

void irq_on(void) {
  pending_at_on = (int)S.press;
  irq_is_on = 1;
  ons++;
  if (press_after_on) {
    S.press = 1; S.began = 888; S.settled = 908;
    press_after_on = 0;
  }
}

void wdt_feed(void) { feeds++; }
uint32_t now_ms(void) { return 5000; }
uint32_t now_us(void) { return 5000000; }
void leds_set(uint32_t leds) { (void)leds; }
void put_str(const char *s) { strncat(out, s, sizeof out - strlen(out) - 1); }
void put_dec(uint32_t v) { char b[16]; snprintf(b, sizeof b, "%u", v); put_str(b); }
void screen_show(const struct game *g, uint32_t ev) { (void)g; (void)ev; }

int main(void) {
  struct play p;
  char msg[600];
  play_init(&p, 0);

  /* 1. every pass feeds the watchdog, even when nothing happens */
  int fed_each = 1;
  for (int i = 0; i < 5; i++) {
    int before = feeds;
    play_step(&p, &S);
    if (feeds == before) fed_each = 0;
  }
  int ok = fed_each;
  if (ok) snprintf(msg, sizeof msg, "play_step() feeds the watchdog in every pass, also when nothing happens");
  else snprintf(msg, sizeof msg, "in 5 passes with nothing to do, play_step() called wdt_feed() %d times; want at least once in every pass (checkpoint 4: feed it in play_step, the main loop)", feeds);
  check(ok, "play_step", msg);

  /* 2. a press that arrives just before interrupts go off is seen at once */
  out[0] = '\0';
  press_before_off = 1;
  press_after_on = 1;
  offs = ons = 0;
  play_step(&p, &S);
  ok = strstr(out, "press: began 777 ms, settled 797 ms\n") != NULL;
  if (ok) snprintf(msg, sizeof msg, "the press is read after irq_off(): a press that came just before is taken in this pass");
  else snprintf(msg, sizeof msg, "a press that arrived just before irq_off() was not taken in that pass (irq_off called %d times; output \"%.80s\") (checkpoint 4: irq_off() before reading s->press)", offs, out);
  check(ok, "play_step", msg);

  /* 3. the flag is cleared before interrupts come back on */
  ok = pending_at_on == 0 && offs >= 1 && offs == ons && irq_is_on;
  if (ok) snprintf(msg, sizeof msg, "s->press is cleared while interrupts are off, and they are on again at the end of the pass");
  else snprintf(msg, sizeof msg, "irq_off %d times, irq_on %d times, s->press was %d when interrupts came back on, interrupts %s at the end; want both called, s->press 0 by then, and on (checkpoint 4: clear s->press, then irq_on())",
                offs, ons, pending_at_on, irq_is_on ? "on" : "off");
  check(ok, "play_step", msg);

  /* 4. a press that arrives just after is kept for the next pass */
  out[0] = '\0';
  play_step(&p, &S);
  ok = strstr(out, "press: began 888 ms, settled 908 ms\n") != NULL;
  if (ok) snprintf(msg, sizeof msg, "a press that came just after irq_on() is not lost: the next pass takes it");
  else snprintf(msg, sizeof msg, "a press that arrived just after irq_on() was lost (output of the next pass: \"%.80s\") (checkpoint 4: clear s->press before irq_on(), not after)", out);
  check(ok, "play_step", msg);

  return failed;
}
