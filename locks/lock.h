/* lock.h: the three locks count.c can use (lock.c has the code). */
#ifndef LOCK_H
#define LOCK_H

void flag_lock(void);
void flag_unlock(void);

void mutex_lock(void);
void mutex_unlock(void);

void spin_lock(void);
void spin_unlock(void);

#endif
