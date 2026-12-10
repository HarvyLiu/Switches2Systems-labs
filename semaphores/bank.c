/* bank.c: accounts and transfers. bank_init and bank_free are given.
 *
 * TODO (checkpoint 3): transfer locks the account it takes money from
 * first. A thread moving money from 0 to 1 and another moving money from 1
 * to 0 can then each hold one lock and wait for the other's: a deadlock.
 * Make every transfer follow one order rule: lock the lower-numbered
 * account first, then the higher one. The rest of the function stays. */
#include "bank.h"

void bank_init(account_t *acc, int n, long each) {
  for (int i = 0; i < n; i++) {
    pthread_mutex_init(&acc[i].lock, NULL);
    acc[i].balance = each;
  }
}

void bank_free(account_t *acc, int n) {
  for (int i = 0; i < n; i++) pthread_mutex_destroy(&acc[i].lock);
}

void transfer(account_t *acc, int from, int to, long amount) {
  if (from == to) return; /* one account: nothing to move, and no lock twice */
  pthread_mutex_lock(&acc[from].lock);
  pthread_mutex_lock(&acc[to].lock);
  acc[from].balance -= amount;
  acc[to].balance += amount;
  pthread_mutex_unlock(&acc[to].lock);
  pthread_mutex_unlock(&acc[from].lock);
}
