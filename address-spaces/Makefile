# Makefile for the address-spaces lab (Part 22, "Address Spaces").
#
#   make         build ./samevar (a global after fork) and ./heapvar (an int
#                on the heap after fork; its child is Exercise 3)
#   make test    build both with AddressSanitizer and UBSan, and run test.sh
#   make clean   remove everything make built
#
# -D_POSIX_C_SOURCE=200809L: fork and waitpid are POSIX, not ISO C, and with
# -std=c17 the headers show only ISO C unless asked.

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests pass.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := samevar heapvar

all: $(PROGS)

samevar: samevar.c
	$(CC) $(CFLAGS) -o $@ samevar.c

heapvar: heapvar.c
	$(CC) $(CFLAGS) -o $@ heapvar.c

samevar_san: samevar.c
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ samevar.c

heapvar_san: heapvar.c
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ heapvar.c

test: samevar_san heapvar_san
	@sh ./test.sh

clean:
	rm -f $(PROGS) samevar_san heapvar_san out.tmp err.tmp

.PHONY: all test clean
