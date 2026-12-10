/*
 * log.h: one line of the crossing's UART log. Pure logic: no registers, so
 * tests/test_log.c can test it on your own computer. There is no C library
 * on the board (no printf), so log_line() writes the digits itself.
 */
#ifndef LOG_H
#define LOG_H

#include <stdint.h>

/* The longest line, with its \r\n and the 0 after it, fits in LOG_MAX bytes. */
#define LOG_MAX 64

/*
 * Write the line for a state that began ms milliseconds after the start:
 *
 *     <ms> ms: <name>, presses <presses>\r\n
 *
 * for example "2000 ms: cars red and amber, presses 1\r\n". The numbers are
 * in decimal with no leading zeros (0 is "0"). buf has room for LOG_MAX
 * bytes; the line ends with a 0 byte, as a C string does. Returns the
 * length of the line, without the 0.
 */
uint32_t log_line(char *buf, uint32_t ms, const char *name, uint32_t presses);

#endif
