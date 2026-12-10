# Makefile for the gdb chapter's lab.
#
#   make         build ./digits, with debug information (-g) for gdb
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC       := gcc
# -g keeps line numbers and variable names for gdb; -O0 keeps every line.
CFLAGS   := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: digits

digits: main.c digits.c digits.h
	$(CC) $(CFLAGS) -o $@ main.c digits.c

test_digits: test_digits.c digits.c digits.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_digits.c digits.c

test: test_digits
	./test_digits

clean:
	rm -f digits digits-nog test_digits

.PHONY: all test clean
