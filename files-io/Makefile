# Makefile for the files-io lab (Part 15, "Reading and Writing Files").
#
#   make         build the demos (lines, nocheck, readcount, devfull, modes)
#                and ./brighten
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := brighten lines nocheck readcount devfull modes

all: $(PROGS)

brighten: brighten.c image.c image.h
	$(CC) $(CFLAGS) -o $@ brighten.c image.c

lines: lines.c
	$(CC) $(CFLAGS) -o $@ lines.c

nocheck: nocheck.c
	$(CC) $(CFLAGS) -o $@ nocheck.c

readcount: readcount.c
	$(CC) $(CFLAGS) -o $@ readcount.c

devfull: devfull.c
	$(CC) $(CFLAGS) -o $@ devfull.c

modes: modes.c
	$(CC) $(CFLAGS) -o $@ modes.c

test_files: test_files.c image.c image.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_files.c image.c

test: test_files
	./test_files

clean:
	rm -f $(PROGS) test_files mode-w.out mode-wb.out out.rgb out.bin short.rgb empty.rgb exact.rgb saved.rgb

.PHONY: all test clean
