# Makefile for the concurrency-project lab (Part 23, "Project: A Thread-Safe
# Work Queue").
#
#   make          build ./tiles (your queue, workers and check) and
#                 ./tiles_nolock (the same, with the broken queue_nolock.c)
#   make tiles_nolock_tsan
#                 the broken queue with ThreadSanitizer (run it with setarch -R)
#   make test     build the tests with AddressSanitizer and UBSan, and
#                 tiles_tsan with ThreadSanitizer, then run tests/run.sh
#   make clean    remove everything make built
#
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides the POSIX
# names this lab uses (nanosleep, dup). -pthread: compile and link for
# threads.

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -pthread -Wall -Wextra -g -O2
# Sanitizer builds for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0. ThreadSanitizer cannot share a
# program with AddressSanitizer, so it gets a build of its own.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined
TSANFLAGS := -fsanitize=thread -O1

COMMON := pool.c check.c filter.c image.c pattern.c
HEADERS := queue.h pool.h check.h filter.h image.h pattern.h
TESTS := test_queue_san test_pool_san test_check_san tiles_san tiles_nolock_san tiles_tsan

all: tiles tiles_nolock

tiles: tiles.c queue.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tiles.c queue.c $(COMMON)

tiles_nolock: tiles.c queue_nolock.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tiles.c queue_nolock.c $(COMMON)

tiles_san: tiles.c queue.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ tiles.c queue.c $(COMMON)

tiles_nolock_san: tiles.c queue_nolock.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ tiles.c queue_nolock.c $(COMMON)

tiles_nolock_tsan: tiles.c queue_nolock.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) $(TSANFLAGS) -o $@ tiles.c queue_nolock.c $(COMMON)

tiles_tsan: tiles.c queue.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) $(TSANFLAGS) -o $@ tiles.c queue.c $(COMMON)

test_queue_san: tests/test_queue.c queue.c queue.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ tests/test_queue.c queue.c

test_pool_san: tests/test_pool.c queue.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ tests/test_pool.c queue.c $(COMMON)

test_check_san: tests/test_check.c check.c check.h image.c image.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ tests/test_check.c check.c image.c

test: $(TESTS)
	@sh tests/run.sh

clean:
	rm -f tiles tiles_nolock tiles_nolock_tsan $(TESTS) out.tmp

.PHONY: all test clean
