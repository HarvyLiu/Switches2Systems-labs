# Makefile for the heap lab.
#
#   make         build the three mistakes (leak, uaf, twice) and gap
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (docs: the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: leak uaf twice gap

leak: leak.c pixel.h
	$(CC) $(CFLAGS) -o $@ leak.c

uaf: uaf.c pixel.h
	$(CC) $(CFLAGS) -o $@ uaf.c

twice: twice.c pixel.h
	$(CC) $(CFLAGS) -o $@ twice.c

gap: gap.c
	$(CC) $(CFLAGS) -o $@ gap.c

test_pixels: test_pixels.c pixel.c pixel.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_pixels.c pixel.c

test: test_pixels
	./test_pixels

clean:
	rm -f leak uaf twice gap test_pixels

.PHONY: all test clean
