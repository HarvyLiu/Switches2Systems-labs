/*
 * xv6lock.c: the heart of xv6's acquire and release (kernel/spinlock.c in
 * xv6-riscv, branch riscv, commit 95ff742), without the parts that turn
 * interrupts off and record which CPU holds the lock. Built for RV32 with
 * the A extension (make xv6lock.o), so objdump can show the instructions.
 */
struct spinlock {
  unsigned int locked; /* 0 = free, 1 = held */
};

void acquire(struct spinlock *lk) {
  while (__atomic_exchange_n(&lk->locked, 1, __ATOMIC_ACQUIRE) != 0)
    ;
}

void release(struct spinlock *lk) {
  __atomic_store_n(&lk->locked, 0, __ATOMIC_RELEASE);
}
