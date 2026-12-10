#include "ticket.h"

int next_ticket(void) {
    int last = 0;      /* BUG: a local starts over on every call */
    last = last + 1;
    return last;
}
