# Makefile for the processes lab (Part 20, "Programs and Processes").
#
#   make         build ./counter and ./spin
#   make test    build the state-machine tests with AddressSanitizer and
#                UBSan, and run them
#   make clean   remove everything make built
#
# -D_POSIX_C_SOURCE=200809L is explained in the next chapter, "fork, exec
# and wait". Every Part 20 lab builds with it.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O0 -D_POSIX_C_SOURCE=200809L
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: counter spin

counter: counter.c
	$(CC) $(CFLAGS) -o $@ counter.c

spin: spin.c
	$(CC) $(CFLAGS) -o $@ spin.c

test_states: test_states.c states.c states.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_states.c states.c

test: test_states
	./test_states

clean:
	rm -f counter spin test_states

.PHONY: all test clean
