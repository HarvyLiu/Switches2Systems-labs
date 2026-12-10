#ifndef DIGITS_H
#define DIGITS_H

/* How many decimal digits n has (n >= 0). 0 has one digit. */
int digit_count(int n);

/* The sum of the decimal digits of n (n >= 0). 1234 gives 1 + 2 + 3 + 4 = 10. */
int digit_sum(int n);

/* The smallest and the largest decimal digit of n (n >= 0), stored in *lo and *hi. */
void min_max_digit(int n, int *lo, int *hi);

#endif
