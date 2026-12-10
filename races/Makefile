# Makefile for the races lab (Part 23, "Races").
#
#   make         build ./race (the racy counter, -O2), ./race_nv (the same
#                without volatile), ./race_tsan (race with ThreadSanitizer)
#                and ./split (your program)
#   make test    build ./split_san (split with AddressSanitizer and UBSan)
#                and ./split_tsan (split with ThreadSanitizer), and run
#                test.sh
#   make clean   remove everything make built
#
# -pthread: compile and link for POSIX threads.
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides some POSIX
# names; the Part 23 labs all use the same line.
# ThreadSanitizer cannot be combined with AddressSanitizer, so split gets one
# build of each. Run a TSan build as setarch -R ./prog (the chapter says why).

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -pthread -Wall -Wextra -g
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests pass.
SANFLAGS := -O0 -fsanitize=address,undefined -fno-sanitize-recover=undefined
TSANFLAGS := -O1 -fsanitize=thread

all: race race_nv race_tsan split

race: race.c
	$(CC) $(CFLAGS) -O2 -o $@ race.c

race_nv: race.c
	$(CC) $(CFLAGS) -O2 -DNO_VOLATILE -o $@ race.c

race_tsan: race.c
	$(CC) $(CFLAGS) $(TSANFLAGS) -o $@ race.c

split: split.c
	$(CC) $(CFLAGS) -O0 -o $@ split.c

split_san: split.c
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ split.c

split_tsan: split.c
	$(CC) $(CFLAGS) $(TSANFLAGS) -o $@ split.c

test: race split_san split_tsan
	@sh ./test.sh

clean:
	rm -f race race_nv race_tsan split split_san split_tsan tsan.txt out.tmp err.tmp

.PHONY: all test clean
