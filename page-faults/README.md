# Page faults and mmap

The lab for Part 22, "Page Faults and mmap".

- `null.c`: stores through a null pointer, the crash from "When a Program Crashes". Run it with `strace -qq -e trace=none ./null` to see the signal's details.
- `rostore.c`: writes into a string literal, which lives on a read-only page.
- `touch.c`: asks for 100 MiB with `malloc`, writes one byte in every page, and counts the page faults with `getrusage`.
- `mapread.c` and `mapfile.c`: print one pixel of `sample.rgb` (the 16 by 16 raw RGB picture from "Reading and Writing Files") through `mmap`. You write `map_file` in `mapfile.c`; the comment above it lists the steps.

```
make            # build all four programs
./mapread sample.rgb 0 0
make test       # check map_file (with AddressSanitizer and UBSan)
make clean
```

Before you write `map_file`, `make test` fails with `FAIL  maps sample.rgb: map_file returned NULL`.
