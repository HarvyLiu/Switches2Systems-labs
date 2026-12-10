# Makefile for the c-generics lab.
#
#   make         build ./filter (and the two small examples)
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (docs: the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: filter fnsize

filter: filter.c filters.c imageio.c imageio.h pixel.h
	$(CC) $(CFLAGS) -o $@ filter.c filters.c imageio.c

fnsize: fnsize.c
	$(CC) $(CFLAGS) -o $@ fnsize.c

test_filters: test_filters.c filters.c pixel.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_filters.c filters.c

test: test_filters
	./test_filters

clean:
	rm -f filter fnsize test_filters *.o

.PHONY: all test clean
