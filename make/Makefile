# Makefile for the make lab.
#
#   make         build ./report (and libmini.a, the library it uses)
#   make test    build ./test_mini with extra checks switched on, and run it
#   make clean   remove everything make built

CC       = gcc
CFLAGS   = -Wall -g
# The test build also switches on two checkers that stop the program at the
# first memory or undefined-behavior error. You meet them in Part 14.
SANFLAGS = -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: report

report: main.o libmini.a
	$(CC) $(CFLAGS) -o report main.o libmini.a

main.o: main.c mini.h
	$(CC) $(CFLAGS) -c main.c

clamp.o: clamp.c mini.h
	$(CC) $(CFLAGS) -c clamp.c

digits.o: digits.c mini.h
	$(CC) $(CFLAGS) -c digits.c

libmini.a: clamp.o digits.o
	ar rcs libmini.a clamp.o digits.o

test_mini: test_mini.c clamp.c digits.c mini.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o test_mini test_mini.c clamp.c digits.c

test: test_mini
	./test_mini

clean:
	rm -f report test_mini *.o *.a

.PHONY: all test clean
