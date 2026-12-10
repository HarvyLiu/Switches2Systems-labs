/* sig.h: the handlers you write in sig.c, and the flags they share with main. */
#ifndef SIG_H
#define SIG_H

#include <signal.h>

/* Shared with the handlers. volatile: main must read them from memory every
   time, because a handler can change them between any two instructions.
   sig_atomic_t: a type the handler can write in one go. */
extern volatile sig_atomic_t got_int;    /* on_int sets it to 1 */
extern volatile sig_atomic_t chld_calls; /* how many times on_chld has run */
extern volatile sig_atomic_t reaped;     /* how many children on_chld reaped */

/* Make handler run when signal signo arrives. Returns 0, or -1 if it failed. */
int install(int signo, void (*handler)(int));

/* The handlers. */
void on_int(int signo);
void on_chld(int signo);

#endif
