# Makefile for the structs lab.
#
#   make         build ./layout, which prints how struct entry sits in memory
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: layout

layout: layout.c entry.h
	$(CC) $(CFLAGS) -o $@ layout.c

test_structs: test_structs.c pixel.c pixel.h entry.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_structs.c pixel.c

test: test_structs
	./test_structs

clean:
	rm -f layout test_structs

.PHONY: all test clean
