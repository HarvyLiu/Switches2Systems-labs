# Makefile for the linked-lists lab.
#
#   make         build ./leaky, the chapter's leaking list
#   make test    build the tests with the sanitizers (the leak checker is
#                part of them), run them
#   make clean   remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests (docs: the course's pinned flags). Without
# -fno-sanitize-recover, a UBSan error still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: leaky

leaky: leaky.c
	$(CC) $(CFLAGS) -fsanitize=address -o $@ leaky.c

test_words: test_words.c words.c words.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_words.c words.c

test: test_words
	./test_words

clean:
	rm -f leaky test_words

.PHONY: all test clean
