# Makefile for the first-c lab ("Write and Run Your Own C").
# The chapter has you type the gcc commands yourself; this file is a shortcut
# that the make chapter, later in Part 12, explains.
#
#   make         build ./warnings, ./swap and ./count (warnings are allowed)
#   make test    check all three with test.sh
#   make clean   remove everything make or test.sh built

CC     := gcc
CFLAGS := -std=c17 -Wall -Wextra -g -O0
PROGS  := warnings swap count

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

test:
	@bash test.sh

clean:
	rm -f $(PROGS) $(PROGS:=-test) $(PROGS:=-test.log) a.out hello

.PHONY: all test clean
