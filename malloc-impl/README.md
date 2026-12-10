# Your first allocator (Part 41)

Write `malloc`, `free`, `calloc` and `realloc` yourself: an implicit free
list with boundary tags, first on a private 1 MiB arena under the
sanitizers, then as the real `malloc` of two small programs, on a heap
grown with `sbrk`. The chapter "An Allocator With Headers" walks you
through it; this file is the full list of rules the tests check.

Everything runs on your own Linux, x86-64 or ARM64. The tests were run on
x86-64 only.

## Files

| File | What it is |
|---|---|
| `myalloc.c` | **yours**: the allocator (checkpoints 1-3) |
| `replace.c` | **yours** at the end: `malloc`, `free`, `calloc`, `realloc` that call your `my_` functions (checkpoint 4); its call log is given |
| `myalloc.h` | the names and signatures the tests use (given: do not change) |
| `arena.h`, `arena_static.c`, `arena_sbrk.c` | where the bytes come from: a 1 MiB static array, or the process's heap grown with `sbrk` (given) |
| `check.c` | `my_check` and `my_dump`, the heap checker (given) |
| `test_myalloc.c` | the checks of checkpoints 1-3 (given) |
| `hello.c`, `grow.c` | the programs checkpoint 4 runs on your `malloc` (given) |
| `tests/replace.sh` | the checks of checkpoint 4 (given) |
| `demo.c` | prints your blocks with `my_dump`: `make demo && ./demo` (given) |
| `brk.c`, `mix.c`, `align.c` | for the chapter's try-it steps with `sbrk` and alignment (given) |

You change only `myalloc.c` and `replace.c`. Keep every name and
signature in `myalloc.h`; the `static` helpers in `myalloc.c` are a
suggestion.

## Checkpoints

```
make test-tags      # 1: my_pack, my_size, my_used, my_footer, my_next,
                    #    my_prev, my_block_size, my_init
make test-malloc    # 2: my_malloc: first fit, splitting, growing the heap
make test-free      # 3: my_free and the four coalescing cases, my_calloc,
                    #    my_realloc, 4000 random requests
make test-replace   # 4: replace.c: hello and grow run on your malloc
make test           # all four, in order
make clean
```

- Each check prints `PASS` or `FAIL`; a checkpoint stops at its first
  `FAIL`, and `make test` stops at the first checkpoint that fails.
- Checkpoints 1-3 build `test_myalloc` with AddressSanitizer and
  UndefinedBehaviorSanitizer, on `arena_static.c`. Before each case the
  test calls `arena_reset()` and then `my_init()`.
- Checkpoint 4 builds `hello` and `grow` **without sanitizers** (ASan
  brings its own `malloc`), on `arena_sbrk.c`.
- After almost every step the tests call `my_check()`, which must find
  nothing.
- Every build uses `-std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra
  -Werror=implicit-function-declaration`: calling a function with no
  declaration is an error, not a warning.

## The arena

Your allocator gets bytes only from `arena_grow(n)` (see `arena.h`): like
`sbrk(n)`, it returns the old top of the arena and moves the top up by `n`
bytes, or returns `NULL` with `errno` set to `ENOMEM` when there is no
room. `arena_lo()` is the arena's first byte and `arena_hi()` one past the
last byte handed out. Offsets in the tests are counted from `arena_lo()`.
The static arena starts at a multiple of 16 and holds exactly 1 MiB
(1048576 bytes). Never call `sbrk` or the C library's `malloc` yourself.

## The block format

- A **tag** is one 8-byte word (`size_t`): the block size, a multiple of
  16, with bit 0 set while the block is in use. Bits 1-3 are always 0.
  `my_pack(48, 1)` is `0x31`. `my_size(p)` reads the tag at address `p`
  and clears its low 4 bits; `my_used(p)` returns its bit 0 (1 or 0).
- A **block** is an 8-byte header, the payload, and an 8-byte footer.
  Header and footer hold the same tag. The size counts the whole block,
  header and footer included. `hdr` always means the address of a block's
  header; the payload starts at `hdr + 8`, and that is the pointer
  `my_malloc` returns.
- `my_footer(hdr)` is `hdr + size - 8`, `my_next(hdr)` is `hdr + size`,
  and `my_prev(hdr)` reads the previous block's size from its footer, the
  word just before `hdr`, and returns `hdr` minus that size.
- **Block size** for `malloc(n)`: `n + 16` rounded up to a multiple of
  16, and at least 32. So `n` = 0 to 16 takes 32 bytes, 17 to 32 takes 48,
  100 takes 128, 5000 takes 5024. `my_block_size(n)` returns it, or 0 when
  `n + 31` does not fit in a `size_t` (then the request fails).
- Every payload is 16-aligned (`alignof(max_align_t)` is 16 on x86-64
  and ARM64 Linux).

## The heap

`my_init()` starts an empty heap with one call `arena_grow(pad + 32)`,
where `pad` (0 to 15) is how far `arena_hi()` is below the next multiple
of 16, `(16 - (uintptr_t)arena_hi() % 16) % 16` (0 on the static arena). With `start` the returned address plus
`pad`, it writes four words:

```
start +  0   pad word         0
start +  8   prologue header  16|1   (0x11)
start + 16   prologue footer  16|1   (0x11)
start + 24   epilogue header   0|1   (0x1)
```

It returns 0, or -1 when `arena_grow` fails. After `my_init` the heap is
32 bytes. The prologue is a 16-byte block that is always in use, and the
epilogue a header of size 0 that is always in use: so no block ever
merges past either end, and a walk stops at size 0. Blocks lie between
them: the first block's header is at offset 24 and its payload at 32.
`my_malloc` calls `my_init` itself if it has not run yet (the programs of
checkpoint 4 never call it); the tests call it after every
`arena_reset()`. To know whether it has run, keep a `static` pointer that
starts as `NULL` and that `my_init` sets (for example to the prologue).

## my_malloc (checkpoint 2)

1. `need = my_block_size(size)`; if it is 0, set `errno = ENOMEM` and
   return `NULL`. `my_malloc(0)` returns a 32-byte block.
2. **First fit:** walk the blocks from the first one (offset 24) to the
   epilogue; take the first free block whose size is at least `need`.
3. If none fits, **grow the heap** by `max(need, 4096)` bytes: call
   `arena_grow(bytes)`; if it returns `NULL`, return `NULL` (`errno` is
   already `ENOMEM`) and leave the heap as it was. Otherwise the old
   epilogue word (the 8 bytes just below the returned address) becomes the
   header of a free block of `bytes` bytes, its footer is the word just
   before the new epilogue, and the new epilogue `0|1` takes the last 8
   bytes of the new space. Then
   **coalesce** that block with the block before it if that one is free
   (checkpoint 3: until you write coalescing, the new block stays
   separate), and use the result.
4. **Place:** if the block's size minus `need` is 32 or more, split it:
   the first `need` bytes become the block in use, the rest a free block
   right after it. Otherwise hand out the whole block (its size stays).
5. Return the payload: header + 8.

So on a fresh heap `my_malloc(1)` returns offset 32 and the heap grows to
32 + 4096 = 4128 bytes, with a free 4064-byte block left at offset 56.

## my_free and coalescing (checkpoint 3)

- `my_free(NULL)` does nothing. `my_free(p)` marks `p`'s block free
  (header and footer) and coalesces it at once with its neighbors, in one
  of four cases: (1) both neighbors in use: nothing merges; (2) only the
  next block is free: they merge, at this block's header; (3) only the
  previous block is free: they merge, at the previous block's header; (4)
  both are free: all three merge, at the previous block's header. The
  merged block gets one header and one footer with the sum of the sizes.
  Each case has its own test.
- `my_free` never changes `errno`.
- Two free blocks are never side by side once a call returns:
  `my_check` reports it.

## my_calloc and my_realloc (checkpoint 3)

- `my_calloc(count, size)`: if `count * size` overflows a `size_t`, set
  `errno = ENOMEM` and return `NULL`; else `my_malloc(count * size)` and
  set those bytes to 0. (If `size` is 0 nothing overflows: test for it
  before dividing by `size`.)
- `my_realloc(p, size)`:
  - `p == NULL`: the same as `my_malloc(size)`.
  - `size == 0`: `my_free(p)` and return `NULL`.
  - `my_block_size(size)` is 0: set `errno = ENOMEM`, return `NULL`, and
    leave `p` as it was.
  - `my_block_size(size)` is not larger than `p`'s block: return `p`;
    nothing changes (no split, no move).
  - Otherwise: `q = my_malloc(size)` first (first fit, growing the heap
    if needed; if it fails return `NULL` and leave `p` as it was), copy
    `p`'s whole payload (its block size minus 16 bytes) to `q`, then
    `my_free(p)`, and return `q`. Do not grow a block in place.

## Why the tests pin the layout

The tests check exact offsets (32, 64, 96, ...), heap sizes (4128, 9152,
...), which block first fit picks, and the offsets of 4000 random
requests. Every allocator that follows the rules above gets the same
numbers, and the next chapter's project starts from your `myalloc.c`.

## replace.c (checkpoint 4)

At the end of `replace.c`, write `malloc`, `free`, `calloc` and `realloc`
with exactly the C library's signatures. Each notes the call in the
given log and then calls your function:

| Function | Notes | Then |
|---|---|---|
| `void *malloc(size_t size)` | `note('m', size)` | `return my_malloc(size);` |
| `void free(void *p)` | `note('f', 0)`, only if `p` is not `NULL` | `my_free(p);` |
| `void *calloc(size_t count, size_t size)` | `note('c', count * size)` | `return my_calloc(count, size);` |
| `void *realloc(void *p, size_t size)` | `note('r', size)` | `return my_realloc(p, size);` |

`hello` and `grow` call `replace_report()`, which prints the log to stderr
with `write` only. The checks: `hello` prints `hello 42`, gets its
`realloc`ed string from your heap, 16-aligned, ends with `my_check: 0
problems`, and its last log line is `calls: m<n> m20 r200 f (4 in all)`
(`m<n>` is `printf` asking for its output buffer; `<n>` depends on where
the output goes). `grow` doubles an array to 100000 `int`s with `realloc`,
makes 1000 strings with `strdup`, frees everything, then asks for
600000 bytes, which must fit without growing the heap. It must print
its four lines (`sum of 0..99999: 4999950000`, `strings intact: 1000 of
1000`, `600000 bytes after free, heap grew: no`, `my_check: 0 problems`)
with at least 2000 calls in its log.
