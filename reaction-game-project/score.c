/*
 * score.c: one line of the score log (score.h). Pure logic: make
 * test-score checks it on your own computer.
 */
#include "score.h"

/* Copy s into buf at position n; return the new position. */
static uint32_t add_str(char *buf, uint32_t n, const char *s) {
  while (*s) buf[n++] = *s++;
  return n;
}

/*
 * TODO (checkpoint 3): v in decimal into buf at position n, with no
 * leading zeros (0 is "0"); return the new position. put_dec in uart0.c
 * does the same on the UART.
 */
static uint32_t add_dec(char *buf, uint32_t n, uint32_t v) {
  (void)buf;
  (void)v;
  return n;
}

/*
 * TODO (checkpoint 3): the line for ev (score.h), built with add_str and
 * add_dec: "round ", the round number, ": ", and then
 *   EV_TIME      g->last, " ms (best ", g->best, " ms)"
 *   EV_TOO_SOON  "too soon"
 *   EV_TOO_SLOW  "too slow"
 * then "\n". Every other event gives "". End buf with '\0' and return the
 * length.
 */
uint32_t score_line(char *buf, const struct game *g, uint32_t ev) {
  uint32_t n = 0;
  (void)g;
  (void)ev;
  (void)add_str;
  (void)add_dec;
  buf[n] = '\0';
  return n;
}
