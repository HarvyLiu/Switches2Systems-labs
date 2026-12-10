/* touch.h: the loop of OSTEP's TLB homework (Chapter 19), on its own so
 * that test_touch.c can check it on small arrays. */
#ifndef TOUCH_H
#define TOUCH_H

/*
 * Add 1 to one int in each of the first `pages` pages of `a`, and do that
 * whole pass `trials` times. `jump` is the number of ints in a page
 * (4096 / sizeof(int) = 1024 on a machine with 4 KiB pages), so page n
 * starts at a[n * jump].
 *
 * spread = 0 ("plain"): touch the first int of each page, a[n * jump].
 * spread = 1: touch page n at a[n * jump + (n % 64) * 16], that is, at byte
 *             (n % 64) * 64 of the page. Needs jump >= 1024.
 */
void touch(int *a, long pages, long jump, long trials, int spread);

#endif
