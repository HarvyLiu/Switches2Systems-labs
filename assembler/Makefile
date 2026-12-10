# Makefile for labs/assembler (Part 36): s2as, your assembler for RV32IM.
#
#   make                 build ./s2as (host C, with ASan and UBSan)
#   make test-tokens     checkpoint 0 (36.1): s2as -t, the tokens of each line
#   make test-symbols    checkpoint 1 (36.1): s2as -s, the symbol table, and
#                        the label errors
#   make test-encode     checkpoint 2 (36.2): the six encoders in encode.c
#   make test-bytes      checkpoint 3 (36.2): every test program, byte for byte
#   make test-errors     checkpoint 4 (36.2): programs s2as must refuse
#   make test-run        checkpoint 5 (36.2): the course programs on your emulator
#   make test            all six in order; stops at the first that fails
#   make test-gnu        (not in make test) your images against GNU as + ld;
#                        make test-gnu P=path/to/prog.s for one program of yours
#   make diff P=NAME     your tests/progs/NAME image against the course's, as
#                        two listings from your emulator's -d
#   make clean           remove everything make built
#
# Your emulator: make test-run and make diff call $(EMU), ../emu/emu unless
# you say otherwise: make test EMU=path, or put a line such as
#   EMU = ../emu/emu
# into a file called config.mk next to this Makefile. make test-gnu links
# with $(LDSCRIPT), your Part 17 link.ld (../bare-metal/link.ld).

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -Werror=implicit-function-declaration -g -O1
# Without -fno-sanitize-recover, a UBSan error would still let ./s2as exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

SRCS := main.c util.c tokens.c symtab.c pass1.c encode.c pass2.c image.c

EMU      ?= ../emu/emu
CROSS    ?= riscv64-unknown-elf-
LDSCRIPT ?= ../bare-metal/link.ld
-include config.mk
export EMU CROSS LDSCRIPT

all: s2as

s2as: $(SRCS) s2as.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ $(SRCS)

build/test_encode: tests/encode/test_encode.c encode.c s2as.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ tests/encode/test_encode.c encode.c

test-tokens: s2as
	@bash tests/check.sh tokens

test-symbols: s2as
	@bash tests/check.sh symbols

test-encode: build/test_encode
	@bash tests/check.sh encode

test-bytes: s2as
	@bash tests/check.sh bytes

test-errors: s2as
	@bash tests/check.sh errors

test-run: s2as
	@bash tests/check.sh run

test: s2as build/test_encode
	@bash tests/check.sh tokens symbols encode bytes errors run

test-gnu: s2as
	@bash tests/check.sh gnu $(P)

diff: s2as
	@bash tests/check.sh diff $(P)

clean:
	rm -rf s2as build

.PHONY: all test test-tokens test-symbols test-encode test-bytes test-errors test-run test-gnu diff clean
