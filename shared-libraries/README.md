# Shared libraries (Part 35)

Make your own shared library, make a program find it at run time, watch a
GOT slot change in gdb, and see where the library sits in a process's
memory. The chapter "Shared Libraries and Dynamic Linking" walks you
through each step; this file is the summary.

Everything runs on your own Linux, x86-64 or ARM64: the checks look for
words and flags, never for addresses.

## Files

| File | What it is |
|---|---|
| `greet.c`, `greet.h` | the library: `greet()` and the variable `greet_count` (given) |
| `main.c` | the program you link three ways; it exits with `greet_count`, so 2 (given) |
| `Makefile` | builds the static half, and runs the tests (given) |
| `build.mk` | yours: the rules for the shared library and the programs; the Makefile includes it |
| `whereis.c` | yours: prints where libgreet.so.1 is mapped in its own memory |
| `answers.txt` | yours: your predictions for gdb |
| `hello.c`, `waiter.c`, `dl.c` | for the chapter's try-it steps (given) |
| `tests/check.sh` | the checks `make test` runs (given) |

The Makefile already builds `libgreet.a` and `main-static-lib`, a static
library and a program linked with it, as in Part 12. Write the other rules
in `build.mk`, and add each new file to `all` there (a line such as
`all: libgreet.so.1`; make adds it to the Makefile's own `all`).

## Checkpoints

```
make test-lib       # 1: libgreet.so.1, compiled with -fPIC, with the soname
                    #    libgreet.so.1, and the link libgreet.so -> libgreet.so.1
make test-find      # 2: main-dyn (-L. -lgreet, RUNPATH $ORIGIN) runs, also
                    #    after the test copies the folder somewhere else
make test-lazy      # 3: main-lazy (-Wl,-z,lazy), and answers.txt against gdb
make test-whereis   # 4: whereis prints the maps lines that name libgreet.so.1
make test           # all four
make clean
```

- Each check prints `PASS` or `FAIL`; a checkpoint stops at its first `FAIL`.
- The checks run without your shell's `LD_LIBRARY_PATH` and `LD_BIND_NOW`,
  so a program that only works with `LD_LIBRARY_PATH=.` fails.
- Checkpoint 2 copies the whole folder into a temporary folder and runs the
  copy from `/`; then it deletes the copy's library, and the copy must stop
  with exit status 127. A RUNPATH that names this folder by its full path
  passes in place but fails here.
- Checkpoint 3 runs gdb on your programs (`gdb -batch`), so it needs a gdb
  that may trace a program, as on a standard Ubuntu.
- A failing gdb check leaves gdb's output in `gdb.log`.
