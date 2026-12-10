# Makefile for the Part 22 project: a page-table walker in C.
#
# You write sv32_walk in walk.c. The harness (harness.c) reads a test file,
# runs every access in it through your walk, and prints one line each, or
# compares the lines with the expected ones.
#
#   make                  build ./walker
#   make run FILE=tests/walk/02-two-level.sv32
#                         the lines for one test file
#   make test-walk        Bare, the two-level walk, megapages, 34-bit PAs
#   make test-faults      every fault, U/SUM/MXR, and the A and D bits
#   make test-generated   seeded cases, and QEMU's case set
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

FILE ?= tests/walk/02-two-level.sv32

all: walker

walker: harness.c walk.c walk.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ harness.c walk.c

run: walker
	./walker $(FILE)

test-walk: walker
	@bash tests/check.sh walk

test-faults: walker
	@bash tests/check.sh faults

test-generated: walker
	@bash tests/check.sh generated

test: walker
	@bash tests/check.sh walk faults generated

clean:
	rm -f walker

.PHONY: all run test test-walk test-faults test-generated clean
