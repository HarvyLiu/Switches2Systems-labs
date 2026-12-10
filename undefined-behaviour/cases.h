/* cases.h: five functions, each with one bug the sanitizers can find. */
#ifndef CASES_H
#define CASES_H

/* Sum of the first n squares, 1*1 + 2*2 + ... + n*n, kept in a heap array. */
int sum_of_squares(int n);

/* The first score in a list of scores, read after the list is released. */
int first_score(void);

/* The middle of two numbers, for a binary search. */
int middle(int low, int high);

/* The letter grade for a score from 0 to 100: 'A', 'B', 'C', 'D' or 'F'. */
char grade_for(int score);

/* A bit mask with the lowest n bits set, for n from 0 to 32. */
unsigned low_bits(int n);

#endif
