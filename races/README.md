# Races

The lab for Part 23, "Races".

- `race.c`: two threads each add 1 to one shared counter n times. It prints `counter = TOTAL (expected 2N)` and always exits 0, because a wrong total is what it is there to show.
- `split.c`: the same count without sharing. You change it: each thread counts into its own slot, and `main` adds the slots after both joins. The comment at the top lists the two steps.

```
make                          # build race, race_nv, race_tsan and split
./race 10000000               # your total will differ from run to run
taskset -c 0 ./race 10000000  # both threads on CPU 0 only
setarch -R ./race_tsan 1000   # ThreadSanitizer; setarch -R is explained in the chapter
make test                     # check split (AddressSanitizer and UBSan, then ThreadSanitizer)
make clean
```

Before you change `split.c`, `make test` fails with `FAIL  no data race under ThreadSanitizer: it reported one. Read tsan.txt: which variable do both threads write?`. TSan's report is left in `tsan.txt`.

Everything was recorded on Ubuntu 24.04 (x86-64) under WSL2 with 2 CPUs. Race totals depend on your machine: on more cores, or a different CPU, you will see other numbers.
