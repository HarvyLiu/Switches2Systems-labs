# Makefile for labs/shared-libraries (Part 35): your own shared library.
#
#   make               build everything "all" names
#   make test          check your build: all four checkpoints
#   make test-lib      checkpoint 1: libgreet.so.1, a shared library
#   make test-find     checkpoint 2: main-dyn finds libgreet.so.1 at run time,
#                      also after its folder moves
#   make test-lazy     checkpoint 3: main-lazy binds lazily; your answers.txt
#                      against gdb
#   make test-whereis  checkpoint 4: whereis prints where libgreet.so.1 is
#                      mapped in its own memory
#   make clean
#
# This file builds libgreet.a and main-static-lib, a static library and a
# program linked with it (as in Part 12). Your rules go in build.mk, which
# this file includes: the chapter shows every flag they need.

CC     := gcc
CFLAGS := -std=c17 -Wall -Wextra -O0 -g

all: libgreet.a main-static-lib

greet.o: greet.c greet.h
	$(CC) $(CFLAGS) -c -o $@ greet.c

libgreet.a: greet.o
	ar rcs $@ greet.o

main-static-lib: main.c greet.h libgreet.a
	$(CC) $(CFLAGS) -o $@ main.c libgreet.a

include build.mk

test: all
	@bash tests/check.sh lib find lazy whereis

test-lib: all
	@bash tests/check.sh lib

test-find: all
	@bash tests/check.sh find

test-lazy: all
	@bash tests/check.sh lazy

test-whereis: all
	@bash tests/check.sh whereis

# The second line removes what the chapter's own commands make, if you
# followed along in this folder.
clean:
	rm -f *.o libgreet.a libgreet.so libgreet.so.1 main-static-lib main-dyn main-lazy whereis gdb.log
	rm -rf hello-dyn hello-static hello-lazy main libgreet-O2.so.1 waiter dl w1.txt w2.txt elsewhere other

.PHONY: all test test-lib test-find test-lazy test-whereis clean
