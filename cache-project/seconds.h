/* seconds.h: a clock for timing loops. */
#ifndef SECONDS_H
#define SECONDS_H

/* Seconds since some fixed moment (not the time of day). Only the difference
 * between two calls means anything: t1 - t0 is how long the code between them
 * took. */
double seconds(void);

#endif
