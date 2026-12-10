# Makefile for the memory-hierarchy lab (Part 18, "The Memory Hierarchy").
#
#   make           build ./rowcol (row and column sums, timed) and ./chase
#   make rowcol0   the same sums built with -O0, to compare
#   make rowcol-novec   -O2, but without reading four pixels per instruction
#   make test      check sum_cols on a small picture (with the sanitizers)
#   make clean     remove everything make built
#
# The timed programs are built with -O2: at -O0 the loop counters live in
# memory, and that slows the row loop for reasons that are not about the
# picture.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -O2
# Sanitizer build for the test: without -fno-sanitize-recover, a UBSan
# error would still let the test exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: rowcol chase

rowcol: rowcol.c seconds.c seconds.h
	$(CC) $(CFLAGS) -o $@ rowcol.c seconds.c

rowcol0: rowcol.c seconds.c seconds.h
	$(CC) -std=c17 -Wall -Wextra -O0 -o $@ rowcol.c seconds.c

rowcol-novec: rowcol.c seconds.c seconds.h
	$(CC) $(CFLAGS) -fno-tree-vectorize -o $@ rowcol.c seconds.c

chase: chase.c seconds.c seconds.h
	$(CC) $(CFLAGS) -o $@ chase.c seconds.c

# A 640 x 480 picture, so the test is quick.
rowcol-test: rowcol.c seconds.c seconds.h
	$(CC) -std=c17 -Wall -Wextra -g -O0 $(SANFLAGS) -DW=640 -DH=480 -o $@ rowcol.c seconds.c

test: rowcol-test
	./rowcol-test

clean:
	rm -f rowcol rowcol0 rowcol-novec chase rowcol-test

.PHONY: all test clean
