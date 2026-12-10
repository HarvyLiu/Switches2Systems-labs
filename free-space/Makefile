# Makefile for labs/free-space (Part 41): a free list inside a 4 KiB array.
#
#   make              build ./demo and ./sizes
#   make test         all four checkpoints, in order
#   make test-split   checkpoint 1: fl_alloc, first fit and splitting
#   make test-free    checkpoint 2: fl_free, the magic check and the list
#                     in address order
#   make test-merge   checkpoint 3: fl_free, coalescing
#   make test-best    checkpoint 4: fl_alloc, best fit
#   make clean
#
#   ./demo                 OSTEP's three blocks of 100, freed, then 300
#   ./demo merge           the same with coalescing
#   ./demo first 176 112   requests from the free chunks 0:320 and 400:240
#   ./demo best 176 112    the same under best fit
#   ./sizes                OSTEP's structs on this computer
#
# Everything is built with AddressSanitizer and UBSan (Part 14), so a
# pointer that leaves the array stops the program with a report.
# -Werror=implicit-function-declaration makes a call to a function with no
# declaration an error, not a warning.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -Werror=implicit-function-declaration -g -O0
# Without -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: demo sizes

demo: demo.c flist.c flist.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ demo.c flist.c

sizes: sizes.c
	$(CC) $(CFLAGS) -o $@ sizes.c

test_flist: test_flist.c flist.c flist.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_flist.c flist.c

test: test_flist
	@bash tests/check.sh split free merge best

test-split: test_flist
	@bash tests/check.sh split

test-free: test_flist
	@bash tests/check.sh free

test-merge: test_flist
	@bash tests/check.sh merge

test-best: test_flist
	@bash tests/check.sh best

clean:
	rm -f demo sizes test_flist

.PHONY: all test test-split test-free test-merge test-best clean
