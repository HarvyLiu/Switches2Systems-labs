# Makefile for the undefined-behaviour lab.
#
#   make          build ./cases and the two extras (wraps, leak)
#   make reports  run the five cases and show each sanitizer report
#   make test     run the five cases and say which are fixed
#   make clean    remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# The pinned sanitizer flags. Without -fno-sanitize-recover=undefined, UBSan
# prints its report and the program still exits with status 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: cases wraps leak

cases: main.c cases.c cases.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ main.c cases.c

wraps: wraps.c
	$(CC) $(CFLAGS) -o $@ wraps.c

leak: leak.c
	$(CC) $(CFLAGS) -fsanitize=address -o $@ leak.c

# Show every report, as the sanitizers print it.
reports: cases
	@for n in 1 2 3 4 5; do echo "=== case $$n"; ./cases $$n; echo "exit status: $$?"; done 2>&1 || true

# One line per case, with the first line of its report when it fails.
test: cases
	@fail=0; \
	for n in 1 2 3 4 5; do \
	  if ./cases $$n >out.$$n 2>err.$$n; then \
	    echo "PASS  $$(cat out.$$n)"; \
	  else \
	    echo "FAIL  case $$n: $$(grep -m1 -E 'ERROR|runtime error' err.$$n | sed -E 's/^==[0-9]+==//')"; \
	    fail=1; \
	  fi; \
	  rm -f out.$$n err.$$n; \
	done; \
	if [ $$fail -eq 0 ]; then echo "All tests passed."; else exit 1; fi

clean:
	rm -f cases wraps leak out.* err.*

.PHONY: all reports test clean
