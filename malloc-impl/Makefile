# Makefile for labs/malloc-impl (Part 41): your first allocator.
#
#   make               build the tests and the two programs
#   make test          all four checkpoints, in order
#   make test-tags     checkpoint 1: tags, block sizes, my_init
#   make test-malloc   checkpoint 2: my_malloc (first fit, split, grow)
#   make test-free     checkpoint 3: my_free (the four coalescing cases),
#                      my_calloc, my_realloc
#   make test-replace  checkpoint 4: your allocator replaces malloc in
#                      hello and grow
#   make demo          your allocator's blocks, printed by my_dump
#   make clean
#
# -Werror=implicit-function-declaration: calling a function that has no
# declaration (such as sbrk without _DEFAULT_SOURCE) stops the build.

CC     := gcc
CFLAGS := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror=implicit-function-declaration -g -O0
SAN    := -fsanitize=address,undefined -fno-sanitize-recover=undefined
ALLOC  := myalloc.c check.c
HDRS   := myalloc.h arena.h

all: test_myalloc hello grow

# Checkpoints 1-3: the private arena, with the sanitizers.
test_myalloc: test_myalloc.c $(ALLOC) arena_static.c $(HDRS)
	$(CC) $(CFLAGS) $(SAN) -o $@ test_myalloc.c $(ALLOC) arena_static.c

# Checkpoint 4: the sbrk arena, without sanitizers (ASan brings its own malloc).
hello: hello.c replace.c $(ALLOC) arena_sbrk.c $(HDRS)
	$(CC) $(CFLAGS) -o $@ hello.c replace.c $(ALLOC) arena_sbrk.c

grow: grow.c replace.c $(ALLOC) arena_sbrk.c $(HDRS)
	$(CC) $(CFLAGS) -o $@ grow.c replace.c $(ALLOC) arena_sbrk.c

# For the chapter: your blocks, printed by my_dump (private arena).
demo: demo.c $(ALLOC) arena_static.c $(HDRS)
	$(CC) $(CFLAGS) $(SAN) -o $@ demo.c $(ALLOC) arena_static.c

test: all
	@timeout 60 ./test_myalloc tags && timeout 60 ./test_myalloc malloc && timeout 60 ./test_myalloc free && sh tests/replace.sh

test-tags: test_myalloc
	@timeout 60 ./test_myalloc tags

test-malloc: test_myalloc
	@timeout 60 ./test_myalloc malloc

test-free: test_myalloc
	@timeout 60 ./test_myalloc free

test-replace: hello grow
	@sh tests/replace.sh

# The second line removes what the chapter's own commands make, if you
# followed along in this folder.
clean:
	rm -f test_myalloc hello grow
	rm -f demo brk brk-posix mix hello-asan align align.o out.txt

.PHONY: all demo test test-tags test-malloc test-free test-replace clean
