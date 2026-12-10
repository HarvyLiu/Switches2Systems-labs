# Makefile for the cache-project lab (Part 18, "Project: A Faster Image Filter").
#
#   make              build ./gen, ./blurtime and ./rottime (with -O2)
#   make big.rgb      make the 3000 x 2000 test picture (18,000,000 bytes)
#   make time-blur    time blur_columns against your blur on big.rgb
#   make time-rotate  time rotate against your rotate_blocked (TILE=8)
#   make test         check that the pictures are right (with the sanitizers)
#   make clean        remove everything make built

CC       := gcc
# Timing needs the optimizer on: at -O0, slow code that has nothing to do
# with the cache hides most of the difference.
CFLAGS   := -std=c17 -Wall -Wextra -g -O2
# Sanitizer build for the tests: without -fno-sanitize-recover, a UBSan
# error would still let the tests exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

W    := 3000
H    := 2000
TILE := 8

PROGS := gen blurtime rottime

all: $(PROGS)

gen: gen.c pattern.c pattern.h image.c image.h
	$(CC) $(CFLAGS) -o $@ gen.c pattern.c image.c

blurtime: blurtime.c filter.c filter.h image.c image.h seconds.c seconds.h
	$(CC) $(CFLAGS) -o $@ blurtime.c filter.c image.c seconds.c

rottime: rottime.c filter.c filter.h image.c image.h seconds.c seconds.h
	$(CC) $(CFLAGS) -o $@ rottime.c filter.c image.c seconds.c

big.rgb: gen
	./gen $(W) $(H) $@

time-blur: blurtime big.rgb
	./blurtime big.rgb $(W) $(H)

time-rotate: rottime big.rgb
	./rottime big.rgb $(W) $(H) $(TILE)

test_filter: test_filter.c filter.c filter.h pattern.c pattern.h image.c image.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ test_filter.c filter.c pattern.c image.c

test: test_filter
	./test_filter

clean:
	rm -f $(PROGS) test_filter big.rgb small.rgb blurred.rgb rotated.rgb

.PHONY: all test clean time-blur time-rotate
