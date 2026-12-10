# Bug Hunt: a small program in four files, with four planted bugs.
#
#   make         build ./bench, the workbench program
#   make test    build ./test_bench and run the tests
#   make clean   remove everything make built
#
# -g keeps line numbers and names for gdb; -O0 keeps every line, so gdb
# can stop on each one. No sanitizers here: they come later in the course.

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0

# Which object files each program is linked from: see objects.mk.
include objects.mk

all: bench

bench: $(BENCH_OBJS)
	$(CC) $(CFLAGS) -o bench $(BENCH_OBJS)

test_bench: $(TEST_OBJS)
	$(CC) $(CFLAGS) -o test_bench $(TEST_OBJS)

main.o: main.c calc.h digits.h
	$(CC) $(CFLAGS) -c main.c

test_bench.o: test_bench.c calc.h digits.h
	$(CC) $(CFLAGS) -c test_bench.c

calc.o: calc.c calc.h
	$(CC) $(CFLAGS) -c calc.c

digits.o: digits.c digits.h
	$(CC) $(CFLAGS) -c digits.c

test: test_bench
	./test_bench

clean:
	rm -f bench test_bench *.o

.PHONY: all test clean
