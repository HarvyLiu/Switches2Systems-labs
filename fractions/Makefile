# Makefile for the fractions lab.
#
#   make         build ./temp, which prints some temperatures
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: temp

temp: temp.c fixed.c fixed.h
	$(CC) $(CFLAGS) -o $@ temp.c fixed.c

test_fixed: test_fixed.c fixed.c fixed.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_fixed.c fixed.c

test: test_fixed
	./test_fixed

clean:
	rm -f temp test_fixed

.PHONY: all test clean
