# Makefile for the shell chapter's lab (a scavenger hunt).
#
#   make         build ./compass, the program the hunt asks you to run
#   make test    check that answer.txt holds the secret word
#   make clean   remove everything make built

CC     := gcc
CFLAGS := -std=c17 -Wall -Wextra -g -O0

all: compass

compass: compass.c
	$(CC) $(CFLAGS) -o $@ compass.c

test:
	@bash tests/check-answer.sh

clean:
	rm -f compass

.PHONY: all test clean
