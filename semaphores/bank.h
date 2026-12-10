/* bank.h: accounts with one lock each, and a transfer between two of them.
 * You fix transfer in bank.c. */
#ifndef BANK_H
#define BANK_H

#include <pthread.h>

typedef struct {
  pthread_mutex_t lock; /* guards balance */
  long balance;
} account_t;

/* Give each of the n accounts its lock and the balance each. */
void bank_init(account_t *acc, int n, long each);
void bank_free(account_t *acc, int n);

/* Move amount from account number from to account number to, holding both
 * accounts' locks, so no other thread sees the money in neither or both. */
void transfer(account_t *acc, int from, int to, long amount);

#endif
