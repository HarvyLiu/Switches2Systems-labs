/*
 * log.c: one line of the UART log (log.h). Pure logic: make test-log
 * checks it on your own computer.
 */
#include "log.h"

/*
 * TODO (checkpoint 3): write the line into buf and return its length.
 *   "<ms> ms: <name>, presses <presses>\r\n", then a 0 byte.
 * Two small helpers make it short: one that copies a string into buf at
 * position n and returns the new n, and one that writes a number in
 * decimal (its digits come out last digit first with % 10 and / 10, so
 * collect them in a small array and copy them back in reverse).
 */
uint32_t log_line(char *buf, uint32_t ms, const char *name, uint32_t presses) {
  (void)ms;
  (void)name;
  (void)presses;
  buf[0] = 0;
  return 0;
}
