# Makefile for the memory-layout lab.
#
#   make         build ./where and ./dangle, the chapter's two programs
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (docs: the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: where dangle

where: where.c
	$(CC) $(CFLAGS) -o $@ where.c

dangle: dangle.c
	$(CC) $(CFLAGS) -o $@ dangle.c

test_memory: test_memory.c ticket.c ticket.h label.c label.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_memory.c ticket.c label.c

test: test_memory
	./test_memory

clean:
	rm -f where dangle test_memory

.PHONY: all test clean
