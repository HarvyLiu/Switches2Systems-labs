# Makefile for the threads lab (Part 23, "Threads and Cores").
#
#   make         build the demos (hello, shared, spin)
#   make test    build test_psum (the tests and your psum.c, with
#                AddressSanitizer and UBSan) and run it, with a time limit
#   make many    build many.c, if you wrote one (the chapter's challenge)
#   make clean   remove everything make built
#
# -D_POSIX_C_SOURCE=200809L: pthreads are POSIX, not ISO C, and with
# -std=c17 alone the headers show only ISO C.
# -pthread: this program uses POSIX threads. gcc's manual says to give it
# both when compiling and when linking; here CFLAGS is used for both.

CC       := gcc
CFLAGS   := -std=c17 -D_POSIX_C_SOURCE=200809L -pthread -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests pass.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined
# test_psum.c watches pthread_create and pthread_join (see its comment).
WRAP     := -Wl,--wrap=pthread_create -Wl,--wrap=pthread_join

DEMOS := hello shared spin

all: $(DEMOS)

hello: hello.c
	$(CC) $(CFLAGS) -o $@ hello.c

shared: shared.c
	$(CC) $(CFLAGS) -o $@ shared.c

spin: spin.c
	$(CC) $(CFLAGS) -o $@ spin.c

many: many.c
	$(CC) $(CFLAGS) -o $@ many.c

test_psum: test_psum.c psum.c psum.h
	$(CC) $(CFLAGS) $(SANFLAGS) $(WRAP) -o $@ test_psum.c psum.c

# The tests run with a time limit: a thread that never returns, or a join
# that waits forever, becomes a FAIL line instead of a test that hangs.
test: test_psum
	@timeout 30 ./test_psum < /dev/null; st=$$?; \
	if [ $$st = 124 ]; then echo "FAIL  test_psum was still running after 30 seconds. Does every thread return?"; fi; \
	exit $$st

clean:
	rm -f $(DEMOS) many test_psum

.PHONY: all test clean
