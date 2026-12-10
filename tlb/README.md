# tlb: the cost of touching many pages

The lab for "Making Translation Fast: the TLB" (Part 22). It is OSTEP's TLB
homework (Chapter 19): touch one `int` in each page of a growing array, and
time each access.

- `touch.c`: the loop. Write its body (`touch.h` says what it must do).
- `make test`: checks `touch()` on small arrays, with AddressSanitizer and
  UBSan. It fails until you write the loop.
- `make`, then `./tlb 16` or `./tlb 16 spread`: one measurement, in
  nanoseconds per access, the fastest of 5 tries.
- `sh sweep.sh` and `sh sweep.sh spread`: the measurement at 1, 2, 4, ...
  32768 pages, each run on CPU 0 (`taskset -c 0`).

The times are your machine's, and they change from run to run. The chapter
shows a recording from one machine and explains how to read the two curves.
