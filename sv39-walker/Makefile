# Makefile for the rv64-sv39 lab: an Sv39 page-table walker in C.
#
# You write sv39_walk in walk.c. The harness (harness.c, Part 22's with
# Sv39's sizes) reads a test file, runs every access in it through your
# walk, and prints one line each, or compares the lines with the expected
# ones.
#
#   make                  build ./walker
#   make run FILE=tests/xv6/trampoline.sv39
#                         the lines for one test file
#   make test-walk        Bare, the canonical check, three levels, superpages
#   make test-faults      every fault, with Sv39's new ones
#   make test-xv6         the real xv6 kernel and user page tables
#   make test             all three
#   make clean
#
# ./walker is a native program, built with AddressSanitizer and UBSan
# (Part 14), so a bad array index or a shift that is too big stops it with a
# report instead of giving a wrong answer quietly.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O1
# Without -fno-sanitize-recover, a UBSan error would still let ./walker exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

FILE ?= tests/xv6/trampoline.sv39

all: walker

walker: harness.c walk.c walk.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ harness.c walk.c

run: walker
	./walker $(FILE)

test-walk: walker
	@bash tests/check.sh walk

test-faults: walker
	@bash tests/check.sh faults

test-xv6: walker
	@bash tests/check.sh xv6

test: walker
	@bash tests/check.sh walk faults xv6

clean:
	rm -f walker

.PHONY: all run test test-walk test-faults test-xv6 clean
