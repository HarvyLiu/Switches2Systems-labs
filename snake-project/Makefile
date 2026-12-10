# Makefile for the Snake project.
#
#   make             build ./snake (the game) and ./seed (the rand demo)
#   make snake-asan  build ./snake-asan: the game with the sanitizers on
#   make test        build ./test_snake with the sanitizers and run it
#   make clean       remove everything make built

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
# The pinned sanitizer flags. Without -fno-sanitize-recover, a UBSan error
# still lets the program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: snake seed

snake: main.c snake.c snake.h
	$(CC) $(CFLAGS) -o $@ main.c snake.c

snake-asan: main.c snake.c snake.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ main.c snake.c

seed: seed.c
	$(CC) $(CFLAGS) -o $@ seed.c

test_snake: test_snake.c snake.c snake.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_snake.c snake.c

test: test_snake
	./test_snake

clean:
	rm -f snake snake-asan seed test_snake

.PHONY: all test clean
