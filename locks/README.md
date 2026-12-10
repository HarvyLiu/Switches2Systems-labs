# Lab: locks

For the chapter "Locks and Atomic Instructions" (Part 23).

`count.c` starts two threads. Each adds 1 to one shared counter, n times,
and every add sits between `lock()` and `unlock()`. The first argument picks
the lock: `none`, `flag`, `mutex` or `spin`. The locks are in `lock.c`.

- `flag` is given. It is OSTEP's flag lock, and it does not work.
- Checkpoint 2: write `mutex_lock` and `mutex_unlock` with
  `pthread_mutex_lock` and `pthread_mutex_unlock` on `count_mutex`.
- Checkpoint 3: write `spin_lock` and `spin_unlock` the way xv6 does:
  `__atomic_exchange_n` with `__ATOMIC_ACQUIRE` in a loop, and
  `__atomic_store_n` with `__ATOMIC_RELEASE`.

Commands:

```
make                     # build ./count
./count flag 1000000     # try a lock
make test                # ThreadSanitizer and five runs for each lock
make xv6lock.o           # xv6's lock code, compiled for RV32 with atomics
riscv64-unknown-elf-objdump -d xv6lock.o
make clean
```

`make test` runs ThreadSanitizer as `setarch -R ./count_tsan`, because this
Ubuntu kernel randomizes addresses more than this ThreadSanitizer expects.
