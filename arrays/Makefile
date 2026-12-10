# Makefile for the arrays lab (Part 14, "Arrays and Pointer Arithmetic").
#
#   make         build ./show, ./brighten and ./mirror
#   make test    build the tests with AddressSanitizer and UBSan, run them
#   make decay   build the demo ./decay (an array passed to a function)
#   make clean   remove everything make built

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O0
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := show brighten mirror

all: $(PROGS)

show: show.c picture.c house.c picture.h
	$(CC) $(CFLAGS) -o $@ show.c picture.c house.c

brighten: brighten.c picture.c house.c picture.h
	$(CC) $(CFLAGS) -o $@ brighten.c picture.c house.c

mirror: mirror.c picture.c house.c picture.h
	$(CC) $(CFLAGS) -o $@ mirror.c picture.c house.c

decay: decay.c
	$(CC) $(CFLAGS) -o $@ decay.c

test_picture: test_picture.c picture.c picture.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_picture.c picture.c

test: test_picture
	./test_picture

clean:
	rm -f $(PROGS) decay test_picture

.PHONY: all test clean
