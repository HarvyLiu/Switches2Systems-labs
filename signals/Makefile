# Makefile for the signals lab (Part 20, "Signals: Messages From the Kernel").
#
#   make         build ./worker (catches Ctrl-C), ./reap (reaps children
#                with SIGCHLD) and ./crash (writes through a null pointer)
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make clean   remove everything make built
#
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides the POSIX names
# (struct sigaction, sigemptyset, kill) that this lab uses.

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := worker reap crash

all: $(PROGS)

worker: worker.c sig.c sig.h
	$(CC) $(CFLAGS) -o $@ worker.c sig.c

reap: reap.c sig.c sig.h
	$(CC) $(CFLAGS) -o $@ reap.c sig.c

crash: crash.c
	$(CC) $(CFLAGS) -o $@ crash.c

test_signals: test_signals.c sig.c sig.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_signals.c sig.c

test: test_signals
	./test_signals

clean:
	rm -f $(PROGS) test_signals

.PHONY: all test clean
