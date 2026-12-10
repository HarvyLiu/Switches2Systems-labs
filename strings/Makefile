# Makefile for the strings lab.
#
#   make         build ./trample and ./smash, the chapter's two overflows
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (docs: the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: trample smash

trample: trample.c
	$(CC) $(CFLAGS) -o $@ trample.c

smash: smash.c
	$(CC) $(CFLAGS) -o $@ smash.c

test_names: test_names.c names.c names.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_names.c names.c

test: test_names
	./test_names

clean:
	rm -f trample smash smash-o2 test_names

.PHONY: all test clean
