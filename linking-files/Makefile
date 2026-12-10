# Makefile for "Many Files and the Linker" (you'll learn to write these in
# the next chapter).
#
#   make         build ./steps: from main.c and collatz.c once you have split
#                the program, from steps.c until then
#   make test    check your split (runs check.sh)
#   make clean   remove everything make built

CC     := gcc
CFLAGS := -std=c17 -Wall -Wextra -g -O0

all: steps

ifneq ($(wildcard main.c),)
steps: main.o collatz.o
	$(CC) $(CFLAGS) -o $@ main.o collatz.o

main.o: main.c collatz.h
	$(CC) $(CFLAGS) -c main.c

collatz.o: collatz.c collatz.h
	$(CC) $(CFLAGS) -c collatz.c
else
steps: steps.c
	$(CC) $(CFLAGS) -o $@ steps.c
endif

test:
	bash check.sh

clean:
	rm -f steps *.o powers/*.o powers/table powers/peek
	rm -rf .check

.PHONY: all test clean
