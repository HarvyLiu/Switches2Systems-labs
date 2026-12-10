/* console.h: the console and keyboard devices (console.c). */
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

void put_char(char c);
void put_str(const char *s);
void put_hex(uint32_t n);
char get_key(void);

/* The two small examples for make asm. */
void stars(void);
void hi(void);

#endif
