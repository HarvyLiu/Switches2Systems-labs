# Makefile for the Part 37 project: source to screen with your own tools.
#
#   make                  say what is still missing (nothing is built here)
#   make check-start      checkpoint 1: your crt0.s with two hand-written mains
#   make check-chain      checkpoint 2: every labs/compiler test program through
#                         your s2cc, your s2as and your emulator
#   make check-bytes      checkpoint 3: each image from your s2as against GNU
#                         as + ld (with your link.ld) + objcopy, byte for byte
#   make test             all three in order; stops at the first that fails
#
#   make run F=prog.c     your whole chain: s2cc, then crt0.s and the .s as
#                         one file through s2as, then your emulator
#   make run S=prog.s     the same from assembly (crt0.s still goes first)
#   make run W=whole.s    a whole program that has its own start: s2as, emulator
#   make gnu F=|S=|W=     the same, but GNU as + ld + objcopy instead of s2as
#   make gcc F=prog.c     gcc -O0 instead of s2cc, then GNU as + ld
#   make cmp F=|S=|W=     your s2as image against GNU's: the first difference
#   make cmp S=x.s IMG=y.text.bin   (or W=) that image file against GNU's
#   make clean
#
# Your tools: config.mk says where they are (S2CC, S2AS, EMU). A value on
# the command line wins: make test EMU=path. CRT0=file uses another
# startup file instead of crt0.s (make run and the like).

CROSS ?= riscv64-unknown-elf-
CRT0  ?= crt0.s
-include config.mk
S2CC  ?= ../compiler/s2cc
S2AS  ?= ../assembler/s2as
EMU   ?= ../emu/emu
# The test programs of labs/compiler: next to your s2cc.
CTESTS ?= $(dir $(S2CC))tests
export CROSS CRT0 S2CC S2AS EMU CTESTS

CHECKS := check-start check-chain check-bytes

all:
	@sh check/run.sh status

$(CHECKS): check-%:
	@sh check/run.sh $*

test:
	@sh check/run.sh all

run gnu gcc cmp:
	@sh check/run.sh $@ "$(F)" "$(S)" "$(W)" "$(IMG)"

clean:
	rm -rf build

.PHONY: all test clean run gnu gcc cmp $(CHECKS)

# WSL2 adds the Windows folders (/mnt/c/...) to PATH, and gcc looks for
# its helper programs in each of them, which makes every gcc run slower.
# So the commands this Makefile runs get PATH without the folders under
# /mnt/. Where PATH has none (Docker, a Linux machine), nothing changes.
ifneq ($(findstring :/mnt/,:$(PATH)),)
export PATH := $(shell printf '%s\n' "$$PATH" | tr ':' '\n' | grep -v '^/mnt/' | paste -sd: -)
endif
