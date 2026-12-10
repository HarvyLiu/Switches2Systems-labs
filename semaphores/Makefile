# Makefile for the semaphores lab (Part 23, "Semaphores and Deadlock").
#
#   make         build the demos (semdemo, bb, deadlock)
#   make test    build ./test_san (the tests with AddressSanitizer and UBSan)
#                and ./test_tsan (with ThreadSanitizer), and run test.sh
#   make clean   remove everything make built
#
# -pthread: compile and link for threads. -D_POSIX_C_SOURCE=200809L: with
# -std=c17 alone, glibc hides POSIX names such as nanosleep.

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0 -pthread
# Sanitizer builds for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0. TSan cannot be combined with ASan.
SANFLAGS  := -fsanitize=address,undefined -fno-sanitize-recover=undefined
TSANFLAGS := -fsanitize=thread -O1

DEMOS := semdemo bb deadlock
LAB   := test.c sbuf.c bank.c sbuf.h bank.h

all: $(DEMOS)

semdemo: semdemo.c
	$(CC) $(CFLAGS) -o $@ semdemo.c

bb: bb.c
	$(CC) $(CFLAGS) -o $@ bb.c

deadlock: deadlock.c
	$(CC) $(CFLAGS) -o $@ deadlock.c

test_san: $(LAB)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test.c sbuf.c bank.c

test_tsan: $(LAB)
	$(CC) $(CFLAGS) $(TSANFLAGS) -o $@ test.c sbuf.c bank.c

test: test_san test_tsan
	@sh ./test.sh

clean:
	rm -f $(DEMOS) test_san test_tsan out.tmp err.tmp

.PHONY: all test clean
