# Makefile for the page-faults lab (Part 22, "Page Faults and mmap").
#
#   make         build ./null (stores through a null pointer), ./rostore
#                (writes into a string literal), ./touch (counts the page
#                faults of touching 100 MiB) and ./mapread (prints a pixel
#                of a picture file through mmap)
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built
#
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides the POSIX names
# (mmap, fstat, getrusage, sysconf) that this lab uses.

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := null rostore touch mapread

all: $(PROGS)

null: null.c
	$(CC) $(CFLAGS) -o $@ null.c

rostore: rostore.c
	$(CC) $(CFLAGS) -o $@ rostore.c

touch: touch.c
	$(CC) $(CFLAGS) -o $@ touch.c

mapread: mapread.c mapfile.c mapfile.h
	$(CC) $(CFLAGS) -o $@ mapread.c mapfile.c

test_mapfile: test_mapfile.c mapfile.c mapfile.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_mapfile.c mapfile.c

# Every test run gets a time limit, so a test that hangs fails instead.
test: test_mapfile
	timeout 10 ./test_mapfile

clean:
	rm -f $(PROGS) test_mapfile empty.bin

.PHONY: all test clean
