#ifndef DIGITS_H
#define DIGITS_H

/* How many decimal digits n has (n is 0 or more). 0 has one digit. */
int count_digits(int n);

/* Puts the smallest decimal digit of n in *lo and the largest in *hi
   (n is 0 or more). Pass NULL for a result you do not need. */
void digit_range(int n, int *lo, int *hi);

#endif
