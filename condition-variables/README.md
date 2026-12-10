# Condition variables: the Part 19 ring, shared by threads

Chapter: "Waiting Your Turn: Condition Variables" (Part 23).

## The files

| File | What it is |
|---|---|
| `wait.c` | One thread waits for main, by spinning (`./wait spin`) or on a condition variable (`./wait cond`). Try it with `time`. |
| `bb.c` | OSTEP's bounded buffer in three versions: `if1`, `while1`, `while2`. `./bb VERSION loops consumers slots`. |
| `ring.h`, `ring.c` | The ring buffer from Part 19, holding ints. No lock, no waiting. Given. |
| `bq.h`, `bq.c` | A bounded queue for threads: the ring plus a lock and two condition variables. **You write `bq_put` and `bq_get` in `bq.c`.** |
| `stress.c` | The stress test: many producer and consumer threads, then a check that every item came out exactly once and in order. |
| `test.sh` | What `make test` runs. Every run has a 10-second limit. |

## Commands

```
make          # build wait, bb and stress
make test     # build stress with the sanitizers and run the tests
make clean
```

`make test` runs `stress_san` (AddressSanitizer and UBSan) and then
`stress_tsan` (ThreadSanitizer). The ThreadSanitizer run uses `setarch -R`,
as in the races chapter: this kernel randomizes addresses more than this
ThreadSanitizer expects, and `setarch -R` turns randomization off for that
one run.

## Checkpoints

1. Run `make test` on the starter. The one-thread test passes; the others fail.
2. Write `bq_put` and `bq_get` (the TODO comments say the steps). Run `make test` until all six pass.
3. Change one `while` in your `bq.c` to `if`, run `make test` a few times, and read which tests fail. Then change it back.

Tested in the course's Ubuntu 24.04 toolchain image (x86-64, gcc 13, 2 CPUs),
under WSL2. Not tested on macOS or ARM64.
