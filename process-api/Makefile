# Makefile for the process-api lab (Part 20, "fork, exec and wait").
#
#   make         build the demos (me, fork1, status, twice, exec1) and ./run
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC       := gcc
# -D_POSIX_C_SOURCE=200809L: fork, pid_t and the rest of this lab are POSIX,
# not ISO C, and with -std=c17 the headers show only ISO C unless asked.
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := me fork1 status twice exec1 run

all: $(PROGS)

me: me.c
	$(CC) $(CFLAGS) -o $@ me.c

fork1: fork1.c
	$(CC) $(CFLAGS) -o $@ fork1.c

status: status.c
	$(CC) $(CFLAGS) -o $@ status.c

twice: twice.c
	$(CC) $(CFLAGS) -o $@ twice.c

twice-flush: twice.c
	$(CC) $(CFLAGS) -DFLUSH -o $@ twice.c

exec1: exec1.c
	$(CC) $(CFLAGS) -o $@ exec1.c

run: run.c runcmd.c runcmd.h
	$(CC) $(CFLAGS) -o $@ run.c runcmd.c

test_run: test_run.c runcmd.c runcmd.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_run.c runcmd.c

test: test_run
	./test_run

clean:
	rm -f $(PROGS) twice-flush test_run out.txt waited.txt tr.*

.PHONY: all test clean
