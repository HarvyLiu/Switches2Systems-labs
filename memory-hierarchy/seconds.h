/* seconds.h: a clock for timing code. */
#ifndef SECONDS_H
#define SECONDS_H

/* The time in seconds, as a double, from a clock that only moves forward.
 * Only differences mean anything: call it before and after, and subtract. */
double seconds(void);

#endif
