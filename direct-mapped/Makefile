# Makefile for the direct-mapped lab.
#
#   make          build rows and cols (N = 1024)
#   make N=2048   build them for a 2048 x 2048 picture instead
#   make test     build both and check that they print the same sum
#   make clean    remove everything make built, and cachegrind's output files
#
# -O1, so that each a[i][j] is one load instruction. At -O2 gcc may read
# several values with one instruction, and the counts the chapter works out
# by hand change.

CC     := gcc
N      ?= 1024
CFLAGS := -std=c17 -Wall -Wextra -g -O1 -DN=$(N)

all: rows cols

rows: rows.c
	$(CC) $(CFLAGS) -o $@ rows.c

cols: cols.c
	$(CC) $(CFLAGS) -o $@ cols.c

test: rows cols
	@./rows > rows.out
	@./cols > cols.out
	@if cmp -s rows.out cols.out; then echo "PASS  rows and cols print the same sum"; else echo "FAIL  rows and cols differ"; cat rows.out cols.out; exit 1; fi
	@rm -f rows.out cols.out

clean:
	rm -f rows cols rows.out cols.out cachegrind.out.*

.PHONY: all test clean rows cols
