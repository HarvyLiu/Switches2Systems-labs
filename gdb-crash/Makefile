# Makefile for the gdb-crash lab.
#
#   make         build null, winner, factorial and peek
#   make test    build them, then check winner and factorial
#   make clean   remove everything make built
#
# -g keeps line numbers and variable names for gdb; -O0 keeps every line.
# No sanitizers here: this lab is about seeing a real crash, as the operating
# system reports it.

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
PROGS   := null winner factorial peek

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

test: winner factorial
	bash run-tests.sh

clean:
	rm -f $(PROGS) core core.*

.PHONY: all test clean
