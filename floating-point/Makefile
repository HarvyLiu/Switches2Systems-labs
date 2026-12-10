# Makefile for the floating-point lab.
#
#   make         build ./sum, ./show, ./limits and ./fields
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: sum show limits fields

sum: sum.c
	$(CC) $(CFLAGS) -o $@ sum.c

show: show.c
	$(CC) $(CFLAGS) -o $@ show.c

limits: limits.c
	$(CC) $(CFLAGS) -o $@ limits.c

fields: fields.c fpbits.c fpbits.h
	$(CC) $(CFLAGS) -o $@ fields.c fpbits.c

test_fpbits: test_fpbits.c fpbits.c fpbits.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_fpbits.c fpbits.c

test: test_fpbits
	./test_fpbits

clean:
	rm -f sum show limits fields test_fpbits

.PHONY: all test clean
