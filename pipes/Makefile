# Makefile for the pipes lab (Part 20, "Redirection and Pipes").
#
#   make         build the demos (upper, redir, pipedemo, feed) and ./pipe2
#   make test    build ./pipe2_san (pipe2 with AddressSanitizer and UBSan) and
#                ./upper, and run test.sh on ./pipe2_san
#   make from    build from.c, if you wrote one (the chapter's challenge)
#   make clean   remove everything make built
#
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides the POSIX
# names (pid_t, and others) that these programs use.

CC     := gcc
CFLAGS := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests pass.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

DEMOS := upper redir pipedemo feed

all: $(DEMOS) pipe2

upper: upper.c
	$(CC) $(CFLAGS) -o $@ upper.c

redir: redir.c
	$(CC) $(CFLAGS) -o $@ redir.c

pipedemo: pipedemo.c
	$(CC) $(CFLAGS) -o $@ pipedemo.c

feed: feed.c
	$(CC) $(CFLAGS) -o $@ feed.c

pipe2: pipe2.c pipeline.c pipeline.h
	$(CC) $(CFLAGS) -o $@ pipe2.c pipeline.c

pipe2_san: pipe2.c pipeline.c pipeline.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ pipe2.c pipeline.c

test: pipe2_san upper
	@PROG=./pipe2_san sh ./test.sh

clean:
	rm -f $(DEMOS) pipe2 pipe2_san from out.txt list.txt both.txt err.txt err.tmp out.tmp tr.*

.PHONY: all test clean
