# Project: Bug Hunt

A small program in four C files (`main.c`, `calc.c`, `digits.c` and the
tests in `test_bench.c`) with four planted bugs. The file `objects.mk` lists the
object files each program is linked from. The course page walks you
through finding each one with your tools: the compiler's warnings, the
linker's errors, and gdb.

    make         build ./bench
    make test    build ./test_bench and run the tests
    make clean   remove everything make built

You are done when `make` prints no warnings and `make test` ends with
`ALL PASS`.
