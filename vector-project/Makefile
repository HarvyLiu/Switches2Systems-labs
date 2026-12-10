# Makefile for the vector project (Switches -> Systems, Part 14).
#
#   make              build ./demo
#   make test         build the tests with AddressSanitizer and UBSan, run them
#   make challenge    the same, with the vec_reserve test added
#   make memcheck     run the tests under valgrind instead (no sanitizers)
#   make stale        build and run ./stale (a pointer kept across a push)
#   make stale-asan   the same, built with AddressSanitizer
#   make moves        build and run ./moves (does realloc move the block?)
#   make clean        remove everything make built

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O0
# The sanitizer flags of the course. Without -fno-sanitize-recover, a UBSan
# error is printed but the program still exits 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: demo

# The library: vec.c and its header, compiled on their own.
vec.o: vec.c vec.h
	$(CC) $(CFLAGS) -c vec.c

demo.o: demo.c vec.h
	$(CC) $(CFLAGS) -c demo.c

demo: demo.o vec.o
	$(CC) $(CFLAGS) -o demo demo.o vec.o

# The tests: their own objects, built with the sanitizers on.
vec_san.o: vec.c vec.h
	$(CC) $(CFLAGS) $(SANFLAGS) -c -o vec_san.o vec.c

test_vec.o: test_vec.c vec.h
	$(CC) $(CFLAGS) $(SANFLAGS) -c test_vec.c

test_vec: test_vec.o vec_san.o
	$(CC) $(CFLAGS) $(SANFLAGS) -o test_vec test_vec.o vec_san.o

test: test_vec
	./test_vec

challenge: vec.c test_vec.c vec.h
	$(CC) $(CFLAGS) $(SANFLAGS) -DCHALLENGE -o test_vec_challenge test_vec.c vec.c
	./test_vec_challenge

memcheck: test_vec.c vec.c vec.h
	$(CC) $(CFLAGS) -o test_vec_plain test_vec.c vec.c
	valgrind --leak-check=full --error-exitcode=1 ./test_vec_plain

stale: stale.c vec.c vec.h
	$(CC) $(CFLAGS) -o stale stale.c vec.c
	./stale

stale-asan: stale.c vec.c vec.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o stale_asan stale.c vec.c
	./stale_asan

moves: moves.c
	$(CC) $(CFLAGS) -o moves moves.c
	./moves

clean:
	rm -f *.o demo test_vec test_vec_challenge test_vec_plain stale stale_asan moves

.PHONY: all test challenge memcheck stale stale-asan moves clean
