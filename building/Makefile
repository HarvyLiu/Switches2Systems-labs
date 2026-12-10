# Makefile for the "Four Stages Inside gcc" lab.
#
#   make         build collatz-onestep, the same program made by one gcc command
#   make test    run stages.sh (your four commands), then check what it made
#   make clean   remove everything make and stages.sh made

CC     := gcc
CFLAGS := -std=c17 -Wall -Wextra -g -O0

all: collatz-onestep

collatz-onestep: collatz.c collatz.h
	$(CC) $(CFLAGS) -o $@ collatz.c

test:
	@rm -f collatz.i collatz.s collatz.o collatz
	@bash stages.sh
	@bash test_stages.sh

clean:
	rm -f collatz-onestep collatz.i collatz.s collatz.o collatz

.PHONY: all test clean
