# Makefile for labs/malloc-project (Part 41's project): an explicit free
# list in your own 41.2 allocator, replayed on the course's traces.
#
# First copy your allocator from labs/malloc-impl, which this folder does
# not have, and freeze it as your yardstick (README.md, steps 1-3):
#   cp ../malloc-impl/myalloc.c .
#   make baseline
#
#   make               build the driver, the tests and the traces
#   make baseline      copy myalloc.c to base/myalloc.c, once: the 41.2
#                      allocator that make score measures yours against
#   make test-list     checkpoint 1: no C library malloc, every trace
#                      correct with my_check after every request, the list
#                      check (test_check), and at least 3x fewer
#                      instructions than base/myalloc.c
#   make score         checkpoint 2 (final): mean utilization at least 68%
#                      and at least 5x fewer instructions
#   make test          both checkpoints, in order
#   make time          wall-clock speed of yours and of the baseline
#                      (advice only: it changes from run to run)
#   make clean         (never deletes base/)
#
# -Werror=implicit-function-declaration: calling a function that has no
# declaration stops the build.

CC     := gcc
WARN   := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror=implicit-function-declaration
# The score is counted on this build: instruction counts change with -O.
CFLAGS := $(WARN) -O2 -g
SAN    := $(WARN) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
HDRS   := myalloc.h arena.h
GEN_TRACES := traces/random-small.trace traces/stripes.trace traces/grow.trace \
              traces/random-large.trace traces/full.trace
TRACES := traces/tiny.trace traces/cases.trace $(GEN_TRACES)

ifeq ($(wildcard myalloc.c),)

COPY := copy myalloc.c from your labs/malloc-impl (README.md, step 1)

all:
	@echo "Nothing built yet: $(COPY):"
	@echo "  cp ../malloc-impl/myalloc.c ."
	@echo "  make baseline"

test test-list score time baseline:
	@echo "FAIL  setup: $(COPY):"
	@echo "  cp ../malloc-impl/myalloc.c ."
	@echo "  make baseline"
	@exit 1

else

all: drive drive-san test_check myalloc.o $(GEN_TRACES) $(if $(wildcard base/myalloc.c),drive-base)

baseline:
	@if [ -e base/myalloc.c ]; then \
	  echo "base/myalloc.c is already there: make baseline freezes your 41.2 allocator only once."; \
	  echo "(To freeze again, copy your 41.2 myalloc.c to base/myalloc.c yourself.)"; \
	else \
	  mkdir -p base && cp myalloc.c base/myalloc.c && \
	  echo "Froze myalloc.c as base/myalloc.c: make score measures your list against it."; \
	fi

# The score build (-O2, no sanitizers): utilization and instruction counts.
drive: drive.c myalloc.c check.c arena_static.c $(HDRS)
	$(CC) $(CFLAGS) -o $@ drive.c myalloc.c check.c arena_static.c

# Your 41.2 allocator, frozen in base/, built the same way.
drive-base: drive.c base/myalloc.c arena_static.c $(HDRS)
	$(CC) $(CFLAGS) -I. -DBASELINE -o $@ drive.c base/myalloc.c arena_static.c

# The correctness build, with AddressSanitizer and UBSan.
drive-san: drive.c myalloc.c check.c arena_static.c $(HDRS)
	$(CC) $(SAN) -o $@ drive.c myalloc.c check.c arena_static.c

test_check: test_check.c myalloc.c check.c arena_static.c $(HDRS)
	$(CC) $(SAN) -o $@ test_check.c myalloc.c check.c arena_static.c

# For the nm -u check: what your allocator calls from outside itself.
myalloc.o: myalloc.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ myalloc.c

gen: gen.c
	$(CC) $(CFLAGS) -o $@ gen.c

$(GEN_TRACES) &: gen
	./gen traces

test-list: all
	@sh tests/list.sh

score: all
	@sh tests/score.sh

test: all
	@sh tests/list.sh && sh tests/score.sh

time: all
	@if [ ! -e base/myalloc.c ]; then echo "No base/myalloc.c yet: make baseline (README.md, step 2)."; exit 1; fi
	@echo "Yours (median of 5 replays; changes from run to run):"
	@timeout 120 ./drive -t 5 $(GEN_TRACES)
	@echo "Your 41.2 allocator, base/myalloc.c:"
	@timeout 120 ./drive-base -t 5 $(GEN_TRACES)

endif

# Never deletes base/: it holds your frozen 41.2 allocator.
clean:
	rm -f drive drive-base drive-san test_check myalloc.o gen $(GEN_TRACES)

.PHONY: all baseline test test-list score time clean
