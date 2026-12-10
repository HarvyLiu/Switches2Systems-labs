# Makefile for labs/linker (Part 35): minild, the course's tiny static
# linker for RV32 object files.
#
#   make                 build ./minild (host C, with ASan and UBSan)
#   make test-elf        checkpoint A (elf): minild -h, -S, -s against readelf
#   make test-resolve    checkpoint B (relocation): define(), strong and weak
#   make test-fields     checkpoint C: the five field writers
#   make test-relocs     checkpoint D: relocate(), every patched word against ld
#   make test-run        checkpoint E: whole images against ld, then run them
#                        on your emulator
#   make test            all five
#   make clean
#
# The tests cross-compile the programs in this folder and in tests/ with
# the course's compiler, link each one twice (GNU ld with --no-relax, then
# objcopy; and ./minild), and compare. They work in build/.
#
# Your emulator: make test-run calls
#   $(EMU) -n STEPS NAME.text.bin NAME.data.bin
# (the Part 17 emulator of labs/emu is enough). Say where it is with
# make test EMU=path, or put a line such as
#   EMU = ../emu/emu
# into a file called config.mk next to this Makefile.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O1
# Without -fno-sanitize-recover, a UBSan error would still let ./minild exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

CROSS ?= riscv64-unknown-elf-
EMU   ?= ../emu/emu
-include config.mk
export CROSS EMU

all: minild

minild: minild.c elfshow.c link.c minild.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ minild.c elfshow.c link.c

test-elf: minild
	@bash tests/check.sh elf

test-resolve: minild
	@bash tests/check.sh resolve

test-fields: minild
	@bash tests/check.sh fields

test-relocs: minild
	@bash tests/check.sh relocs

test-run: minild
	@bash tests/check.sh run

test: minild
	@bash tests/check.sh elf resolve fields relocs run

clean:
	rm -rf minild build *.o *.elf *.bin *.map

.PHONY: all test test-elf test-resolve test-fields test-relocs test-run clean
