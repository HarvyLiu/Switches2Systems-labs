# Makefile for the associativity lab.
#
#   make         build cols1000, cols1024, widths and padded
#   make test    check padded.c: same sum, and few misses under cachegrind
#   make clean   remove everything make built
#
# -O2, as for every timing in Part 18. At -O0 the loop counters live on the
# stack, and the extra accesses would hide part of the effect.

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O2

all: cols1000 cols1024 widths padded

cols1000: cols.c
	$(CC) $(CFLAGS) -DW=1000 -o $@ cols.c

cols1024: cols.c
	$(CC) $(CFLAGS) -DW=1024 -o $@ cols.c

widths: widths.c seconds.c seconds.h
	$(CC) $(CFLAGS) -o $@ widths.c seconds.c

padded: padded.c
	$(CC) $(CFLAGS) -o $@ padded.c

test: padded
	bash check-padded.sh

clean:
	rm -f cols1000 cols1024 widths padded cachegrind.out.*

.PHONY: all test clean
