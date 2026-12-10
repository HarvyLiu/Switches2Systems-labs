# gdb-crash: When a Program Crashes

Four small programs, built with `-g -O0` for gdb:

- `null.c` stores through a null pointer, on purpose.
- `winner.c` doubles the larger of two numbers. It crashes: find out why.
- `factorial.c` works out factorials. It crashes too.
- `peek.c` holds a number to look at, byte by byte, with gdb's `x` command.

```
make          # build all four
make test     # check winner and factorial
make clean    # remove what make built
```

`make test` fails until you fix `winner.c` and `factorial.c`. The course page
shows how to find each bug with `bt` in gdb.
