# Project: a faster, tighter malloc (Part 41)

Turn your 41.2 allocator into one with an **explicit free list**: a doubly
linked list of the free blocks, kept inside them, so `malloc` looks at
free blocks only. Then make one decision of your own that wastes less
space. The course's driver replays the course's own traces on your
allocator, checks every answer, and scores two numbers: peak utilization
and instruction counts, against your own 41.2 allocator. The chapter
"Project: A Faster, Tighter malloc" walks you through it; this file is the
full list of rules the tests check.

Everything runs on your own Linux, x86-64 or ARM64. The tests were run on
x86-64 only, and the instruction counts were measured there only.

## Files

| File | What it is |
|---|---|
| `myalloc.c` | **yours**: copied from `labs/malloc-impl` (step 1), then changed |
| `base/myalloc.c` | your 41.2 allocator, frozen by `make baseline` (step 2): the yardstick |
| `myalloc.h` | the names the tests use: 41.2's, plus `my_check_list` (given: do not change) |
| `arena.h`, `arena_static.c` | the arena: one private 16 MiB array (given) |
| `check.c` | `my_check` and `my_dump` from 41.2; `my_check` now ends with a call to your `my_check_list` (given) |
| `drive.c` | the course's trace driver (given) |
| `gen.c` | writes the five generated traces; `make` runs it (given) |
| `traces/tiny.trace`, `traces/cases.trace` | two 12-request traces to follow by hand (given) |
| `test_check.c`, `tests/*.sh` | the checks of the two checkpoints (given) |

## Getting started

1. Copy your allocator: `cp ../malloc-impl/myalloc.c .` (it must pass
   41.2's `make test`).
2. Freeze it **before you change anything**: `make baseline` copies it to
   `base/myalloc.c`, once. `make score` measures your list against it.
3. Add the new function to the end of `myalloc.c`, for now:
   `int my_check_list(void) { return 0; }`
4. `make`, then `./drive -c traces/*.trace`: your 41.2 allocator on every
   trace. `make test-list` now fails at its first list check.

## The free-list layout

The tests break your list on purpose through this layout, so keep it:

- A free block holds two links in its payload: **`next` at payload offset
  0** (`hdr + 8`) and **`prev` at payload offset 8** (`hdr + 16`). Each is
  the **header address** of the next or previous free block in your list,
  or `NULL` at either end. The first block's `prev` is `NULL`.
- Keep the address of the list's first block in a `static` variable.
  `my_init` must set it to `NULL`: the driver calls `arena_reset()` and
  `my_init()` before every replay. Never call `arena_reset` yourself: the
  heap may never shrink, and the tests fail an allocator that calls it.
- Blocks in use are on no list. A free block is on exactly one list (more
  lists, such as one per size class, are allowed: each one is linked this
  way).
- The block format stays 41.2's: header and footer tags, 16-aligned
  payloads, 32-byte minimum (header 8 + next 8 + prev 8 + footer 8),
  prologue, epilogue, immediate coalescing. `my_check` still checks it.

## The list check (`my_check_list`)

`my_check` (in `check.c`) first walks the tags; only if they are healthy
does it call your `my_check_list`. It must print one line per problem to
stderr, return how many it found, and find at least these:

- a block on the list that is in use;
- a block whose `prev` does not point at the block before it in the list
  (or, for the first block, is not `NULL`);
- a free block that is on no list: count the free blocks in a walk over
  the heap and compare;
- a cycle: stop walking after as many blocks as the heap has free ones,
  and report it. `my_check_list` must always return.

## Checkpoints

```
make test-list   # 1: the explicit list
make score       # 2: the final score
make test        # both, in order
make time        # wall-clock speed, yours and the baseline's (advice only)
make clean       # never deletes base/
```

**Checkpoint 1** (`make test-list`), stops at its first `FAIL`:
1. `nm -u myalloc.o` lists no `malloc`, `calloc`, `realloc`, `free`,
   `sbrk`, `brk` or `mmap` (nor the other C library allocators), and no
   `arena_reset`: every byte comes from `arena_grow`.
2. `./drive-san -c` on all seven traces: every answer correct, `my_check`
   finds nothing after any request, each trace replayed twice; built with
   AddressSanitizer and UBSan.
3. `./test_check`: a healthy heap gives `my_check() == 0`; then four broken
   heaps (a `prev` set to `NULL`, a free block on no list, a block in use
   left on the list, a cycle) must each give a non-zero count.
4. At least **3x fewer instructions** than `base/myalloc.c`, summed over the
   five generated traces.

**Checkpoint 2** (`make score`): correct on all seven traces as above;
**mean peak utilization at least 68%** over the five generated traces; at
least **5x fewer instructions** than `base/myalloc.c`. It prints a table
of both numbers per trace. These thresholds are the course's own.

## The driver and the traces

A trace is one request per line (the course's own format): `alloc <id>
<size>` is `p[id] = my_malloc(size)`, `free <id>` is `my_free(p[id])`,
`realloc <id> <size>` is `p[id] = my_realloc(p[id], size)`; `#` starts a
comment line. Sizes are 1 or more.

- `./drive [-c] [-t reps] traces/x.trace ...` checks every answer (not
  `NULL`, 16-aligned, inside the heap, no overlap, payload bytes kept),
  runs `my_check` after every request with `-c`, and prints one row per
  trace. Each trace runs in a child process, so a crash names the trace
  line it happened at.
- **Peak utilization** is the most payload bytes live at once, divided by
  the heap's size at the end of the trace. A request after which the heap
  is smaller than before fails.
- **Instructions** are counted by valgrind's callgrind inside the driver's
  `one_request` (your `my_malloc`, `my_free`, `my_realloc` and all they
  call): `tests/ir.sh` runs `valgrind --tool=callgrind
  --toggle-collect=one_request ./drive -s traces/x.trace`. Both programs
  are built with `-O2`. Counts are the same on every run on one machine;
  wall time is not, so `make time` is advice only.
- `make` builds `drive` (the score build), `drive-san` (the sanitizer
  build), `drive-base` (on `base/myalloc.c`) and `test_check`.

## Ideas for the space decision

Your list must pass checkpoint 1 first. Then pick at least one change that
raises utilization; measure each with `make score`: the order you keep the
list in, which block you choose (first fit or best fit), how much the heap
grows when nothing fits, `realloc` growing a block where it is, or several
lists by size. Keep `make test-list` passing, and keep 41.2's block
format: `my_check` still wants a footer equal to the header in every
block and bits 1-3 of every tag clear.
