# Makefile for the command-line lab.
#
#   make         build the chapter's programs (echoargs, late, partial, lost, count, greet, myecho)
#   make test    build myecho with AddressSanitizer and UBSan, run test.sh
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (docs: the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGRAMS := echoargs late partial lost count greet myecho

all: $(PROGRAMS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

myecho_test: myecho.c
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ myecho.c

test: myecho_test
	sh test.sh

clean:
	rm -f $(PROGRAMS) myecho_test lost-fixed

.PHONY: all test clean
