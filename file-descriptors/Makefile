# Makefile for the file-descriptors lab (Part 20, "File Descriptors").
#
#   make         build the demos (hello, openfds, rd) and ./mycat
#   make test    build mycat with AddressSanitizer and UBSan, and check it
#                against what cat does
#   make clean   remove everything make built

CC       := gcc
# -D_POSIX_C_SOURCE=200809L: with -std=c17, the headers show only ISO C;
# this asks them for POSIX too, as every Part 20 lab does.
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := mycat hello openfds rd

all: $(PROGS)

mycat: mycat.c
	$(CC) $(CFLAGS) -o $@ mycat.c

hello: hello.c
	$(CC) $(CFLAGS) -o $@ hello.c

openfds: openfds.c
	$(CC) $(CFLAGS) -o $@ openfds.c

rd: rd.c
	$(CC) $(CFLAGS) -o $@ rd.c

mycat_san: mycat.c
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ mycat.c

test: mycat_san
	@bash test_mycat.sh

clean:
	rm -f $(PROGS) mycat_san out.txt hello.txt both.txt big.txt tr

.PHONY: all test clean
