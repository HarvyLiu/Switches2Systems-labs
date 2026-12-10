# Semaphores and Deadlock

The lab for the chapter "Semaphores and Deadlock" (Part 23).

## The demos

`make` builds three programs that the chapter runs:

- `./semdemo`: one semaphore, made with the value 2. Two `sem_wait` calls
  go straight through; the third waits until a helper thread calls
  `sem_post`.
- `./bb`: the bounded buffer with three semaphores (`empty`, `full` and
  `mutex`). `./bb outside` takes the mutex before the wait for a slot or an
  item, and hangs: run it as `timeout 2 ./bb outside`.
- `./deadlock`: two threads take the locks `a` and `b` in opposite orders,
  and get stuck. Run it as `timeout 2 ./deadlock`, or under gdb, press
  Ctrl-C, and type `thread apply all bt`. `./deadlock ordered` makes both
  threads take `a` first, and it finishes.

## Your task

1. **Checkpoint 1.** Run `make test` on the starter. One test passes, and
   one more passes by luck of design (a bank with one thread cannot
   deadlock). Read the FAIL lines.
2. **Checkpoint 2.** In `sbuf.c`, add the semaphore calls to `sbuf_put` and
   `sbuf_get`, three to each, as the comment at the top of the file says.
   The mutex goes on the inside. The five buffer tests should pass.
3. **Checkpoint 3.** In `bank.c`, make `transfer` follow one lock order:
   always lock the lower-numbered account first. `make test` should end
   with `9 of 9 passed`.

## How the tests run

`make test` builds `./test_san` (AddressSanitizer and UBSan) and
`./test_tsan` (ThreadSanitizer), then runs `test.sh`. Every run has a
10-second limit, so a deadlock shows up as a FAIL line instead of a test
that never ends.

ThreadSanitizer runs as `setarch -R ./test_tsan ...`: this kernel
randomizes addresses more than this TSan version expects, and `setarch -R`
turns that off for one run. ThreadSanitizer also warns about a
"lock-order-inversion (potential deadlock)" when two threads took the same
two locks in opposite orders, even on a run that happened not to get stuck.
