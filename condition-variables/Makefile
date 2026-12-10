# Makefile for the condition-variables lab (Part 23, "Waiting Your Turn").
#
#   make         build the demos (wait, bb) and ./stress, the queue's stress test
#   make test    build ./stress_san (AddressSanitizer and UBSan) and
#                ./stress_tsan (ThreadSanitizer), and run test.sh on them
#   make clean   remove everything make built
#
# -pthread: compile and link for POSIX threads, as in the threads chapter.
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides the POSIX names.

CC     := gcc
CFLAGS := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O2 -pthread
# Without -fno-sanitize-recover, a UBSan error would still let the tests pass.
SANFLAGS  := -fsanitize=address,undefined -fno-sanitize-recover=undefined
TSANFLAGS := -fsanitize=thread

QUEUE := stress.c bq.c ring.c bq.h ring.h

all: wait bb stress

wait: wait.c
	$(CC) $(CFLAGS) -o $@ wait.c

bb: bb.c
	$(CC) $(CFLAGS) -o $@ bb.c

stress: $(QUEUE)
	$(CC) $(CFLAGS) -o $@ stress.c bq.c ring.c

stress_san: $(QUEUE)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ stress.c bq.c ring.c

# -O1: ThreadSanitizer's reports name the right lines more often than at -O2.
stress_tsan: $(QUEUE)
	$(CC) $(CFLAGS) -O1 $(TSANFLAGS) -o $@ stress.c bq.c ring.c

test: stress_san stress_tsan
	@sh ./test.sh

clean:
	rm -f wait bb stress stress_san stress_tsan out.tmp err.tmp

.PHONY: all test clean
