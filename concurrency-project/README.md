# concurrency-project: a thread-safe work queue (Part 23)

Worker threads blur the cache project's test picture, one tile at a time.
The tile numbers wait in a bounded queue: `main` puts them in, the workers
take them out. When it works, every tile is done exactly once, and the
picture is byte for byte the one-thread blur.

| Checkpoint | You write | Checked by |
|---|---|---|
| 1. The queue | `queue_put`, `queue_take`, `queue_close` in `queue.c` | `make test`, checkpoint 1 |
| 2. The workers | `worker_main`, `run_pool` in `pool.c` | `make test`, checkpoint 2 |
| 3. The stress test | `check_round` in `check.c` | `make test`, checkpoint 3 |

## What is here

- `queue.h`, `queue.c`: the queue. `queue_init` and `queue_destroy` are written.
- `pool.h`, `pool.c`: the `Job` all workers share, each worker's own `Worker`
  record, and the two functions of checkpoint 2.
- `check.h`, `check.c`: `check_round`, which decides whether a round passed.
- `filter.h`, `filter.c` (finished): `Tile`, the `TileFilter` function
  pointer type, `blur_tile` (the cache project's blur, cut to one tile),
  `invert_tile`, `make_tiles` and `filter_all`, the one-thread answer.
- `image.c`, `pattern.c` (finished, from the cache project): the picture.
- `tiles.c` (finished): the stress test program,
  `./tiles [-invert] WIDTH HEIGHT TILE WORKERS ROUNDS`. The queue has 8 slots.
- `queue_nolock.c` (finished, broken on purpose): a queue whose take reads
  the slot after it lets go of the lock. `make` builds it into
  `./tiles_nolock`, with your workers and your check. Checkpoint 3 passes
  only when your check catches it.
- `tests/`: the checks. `tests/run.sh` runs every check under `timeout 10`.

## Building and testing

`make` builds `./tiles` and `./tiles_nolock` with `-O2`. `make test` builds
the tests with AddressSanitizer and UBSan, and `tiles_tsan` with
ThreadSanitizer, then runs:

1. the queue checks, each one its own run;
2. the pool checks: 1, 4 and 16 workers, a queue of 1 slot, and the invert
   filter (so the filter must come through the pointer);
3. `check_round` on made-up counts, 200 rounds of `tiles_san 37 23 4 4 200`,
   the same 200 rounds with `queue_nolock.c` (which must FAIL), and
   `setarch -R ./tiles_tsan 37 23 4 4 20` (which must report no race).

`setarch -R` turns off address randomization for one run. On the WSL2
kernel the course was recorded on, ThreadSanitizer stops at once without
it ("unexpected memory mapping"). In a Docker container it also needs
`--security-opt seccomp=unconfined`.

A check that is still running after 10 seconds is reported as
`still running after 10 seconds (a deadlock, or a lost wakeup?)`.

Everything was tested in the course's Ubuntu 24.04 image (gcc 13.3, x86-64)
under WSL2 with 2 CPUs. Not tested on a Mac, on ARM64, or on machines with
many cores. This lab measures no speed-up; Track H does.
