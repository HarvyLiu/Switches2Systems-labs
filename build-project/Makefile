# Makefile for the build project (Switches -> Systems, Part 12).
#
#   make         build the library libkit.a and the program ./demo
#   make test    build the test runner ./test_kit and run it
#   make clean   remove everything make built

CC     := gcc
CFLAGS := -std=c17 -Wall -Wextra -g -O0

all: demo

# The kit: one object file per .c file, each rebuilt when its .c or kit.h
# changes.
numbers.o: numbers.c kit.h
	$(CC) $(CFLAGS) -c numbers.c

pointers.o: pointers.c kit.h
	$(CC) $(CFLAGS) -c pointers.c

color.o: color.c kit.h
	$(CC) $(CFLAGS) -c color.c

# The library: the kit's object files bundled into one archive.
libkit.a: numbers.o pointers.o color.o
	ar rcs libkit.a numbers.o pointers.o color.o

# Two programs use the library: the demo and the tests.
demo.o: demo.c kit.h
	$(CC) $(CFLAGS) -c demo.c

demo: demo.o libkit.a
	$(CC) $(CFLAGS) -o demo demo.o libkit.a

test_kit.o: test_kit.c kit.h
	$(CC) $(CFLAGS) -c test_kit.c

test_kit: test_kit.o libkit.a
	$(CC) $(CFLAGS) -o test_kit test_kit.o libkit.a

test: test_kit
	./test_kit

clean:
	rm -f *.o libkit.a demo test_kit

.PHONY: all test clean
