# Threads and Cores: add up an array with several threads

The lab for "Threads and Cores" (Part 23).

- `hello.c`: main starts two threads. Each prints the address of a global,
  the address of its own local, and the CPU it runs on (`sched_getcpu`,
  which is why this one file defines `_GNU_SOURCE`).
- `shared.c`: the experiment of `samevar.c` from the address-spaces lab,
  with a thread in place of a child process.
- `spin.c`: `./spin N` runs N busy threads. Time it with the shell's `time`.
- `psum.h`, `psum.c`: the lab. Write `sum_part` and `parallel_sum`, which
  cut an array into parts and add them up with one thread per part.
- `test_psum.c`: the tests. `make test` builds them with your `psum.c`,
  AddressSanitizer and UBSan, and runs them with a 30-second limit. The
  tests also watch your calls to `pthread_create` and `pthread_join` (the
  comment at the top of the file says how).
- The chapter's challenge, `many.c`, is yours to write; `make many` builds it.

Every build uses `-std=c17 -D_POSIX_C_SOURCE=200809L -pthread`. The thread
output's order, the addresses, the CPU numbers and the times change from run
to run, so no test checks them.
