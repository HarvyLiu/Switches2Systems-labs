# Makefile for the tlb lab (Part 22, "Making Translation Fast: the TLB").
#
#   make         build ./tlb
#   make test    build ./test_touch (with AddressSanitizer and UBSan) and run it
#   make clean   remove everything make built
#
# ./tlb is built with -O0 (OSTEP's homework asks how to keep the compiler
# from removing the loop; this is one answer): with optimization the
# compiler may change the loop, and the time would no longer be one access
# per page.
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides clock_gettime
# and sysconf, which are POSIX, not ISO C.

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests pass.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: tlb

tlb: tlb.c touch.c touch.h
	$(CC) $(CFLAGS) -O0 -o $@ tlb.c touch.c

test_touch: test_touch.c touch.c touch.h
	$(CC) $(CFLAGS) -O0 $(SANFLAGS) -o $@ test_touch.c touch.c

test: test_touch
	timeout 30 ./test_touch

clean:
	rm -f tlb test_touch

.PHONY: all test clean
