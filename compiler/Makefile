# Makefile for Part 37: s2cc, a compiler from a small C to RV32 assembly.
#
#   make                  build ./s2cc (host C, with ASan and UBSan)
#   make check-return     compiler-1:         int main(void) { return 2; }
#   make check-unary      compiler-unary:     - ~ ! and parentheses
#   make check-binary     compiler-binary:    + - * / % and the six comparisons
#   make check-locals     compiler-locals:    variables, =, the frame
#   make check-if         compiler-if:        if/else, blocks, && and ||
#   make check-loops      compiler-loops:     while, for, break, continue
#   make check-functions  compiler-functions: functions, calls, recursion
#   make test             every checkpoint in order; stops at the first that fails
#   make extra            programs beyond the chapters (do ... while, ?:);
#                         not part of make test
#   make run F=prog.c     compile prog.c with ./s2cc, link, run it on your
#                         emulator, and print its exit status
#   make gcc F=prog.c     the same with gcc -O0 instead of ./s2cc, to compare
#                         (gcc's assembly goes to build/gcc/prog.s)
#   make clean
#
# First copy two files from your labs/bare-metal (Part 17), which this
# folder does not have:
#   cp ../bare-metal/start.s ../bare-metal/link.ld .
#
# Your emulator: the tests call
#   $(EMU) -n 1000000 NAME.text.bin NAME.data.bin
# (the Part 17 emulator of labs/emu). Say where it is with make test
# EMU=path, or put a line such as
#   EMU = ../emu/emu
# into a file called config.mk next to this Makefile.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O1 -Werror=implicit-function-declaration
# Without -fno-sanitize-recover, a UBSan error would still let ./s2cc exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

CROSS ?= riscv64-unknown-elf-
EMU   ?= ../emu/emu
-include config.mk
export CROSS EMU

SRCS := main.c util.c lex.c parse.c resolve.c gen.c
HDRS := cc.h util.h

PART17  := start.s link.ld
MISSING := $(filter-out $(wildcard $(PART17)),$(PART17))
COPY    := copy start.s and link.ld from your labs/bare-metal (missing here: $(MISSING))

all: s2cc
ifneq ($(MISSING),)
	@echo "Next: $(COPY):"
	@echo "  cp ../bare-metal/start.s ../bare-metal/link.ld ."
endif

s2cc: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SANFLAGS) -o $@ $(SRCS)

CHECKS := check-return check-unary check-binary check-locals check-if check-loops check-functions

ifneq ($(MISSING),)

test extra run gcc $(CHECKS):
	@echo "FAIL  setup: $(COPY):"
	@echo "  cp ../bare-metal/start.s ../bare-metal/link.ld ."
	@exit 1

else

$(CHECKS): check-%: s2cc
	@sh check/run.sh $*

test: s2cc
	@sh check/run.sh all

extra: s2cc
	@sh check/run.sh extra

ARCH := -march=rv32im -mabi=ilp32
NAME  = $(basename $(notdir $(F)))

run: s2cc
	@test -n "$(F)" || { echo "usage: make run F=prog.c"; exit 2; }
	@mkdir -p build/run
	./s2cc $(F) -o build/run/$(NAME).s
	$(CROSS)gcc $(ARCH) -nostdlib -T link.ld start.s build/run/$(NAME).s tests/rt/check.s tests/rt/lib.c -o build/run/$(NAME).elf
	$(CROSS)objcopy -O binary -j .text build/run/$(NAME).elf build/run/$(NAME).text.bin
	$(CROSS)objcopy -O binary -j .rodata -j .data build/run/$(NAME).elf build/run/$(NAME).data.bin
	@echo "$(EMU) -n 1000000 build/run/$(NAME).text.bin build/run/$(NAME).data.bin"
	@$(EMU) -n 1000000 build/run/$(NAME).text.bin build/run/$(NAME).data.bin; echo "exit status: $$?"

gcc:
	@test -n "$(F)" || { echo "usage: make gcc F=prog.c"; exit 2; }
	@mkdir -p build/gcc
	$(CROSS)gcc $(ARCH) -O0 -std=c17 -ffreestanding -S $(F) -o build/gcc/$(NAME).s
	$(CROSS)gcc $(ARCH) -nostdlib -T link.ld start.s build/gcc/$(NAME).s tests/rt/check.s tests/rt/lib.c -o build/gcc/$(NAME).elf
	$(CROSS)objcopy -O binary -j .text build/gcc/$(NAME).elf build/gcc/$(NAME).text.bin
	$(CROSS)objcopy -O binary -j .rodata -j .data build/gcc/$(NAME).elf build/gcc/$(NAME).data.bin
	@echo "$(EMU) -n 1000000 build/gcc/$(NAME).text.bin build/gcc/$(NAME).data.bin"
	@$(EMU) -n 1000000 build/gcc/$(NAME).text.bin build/gcc/$(NAME).data.bin; echo "exit status: $$?"

endif

clean:
	rm -rf s2cc build

.PHONY: all test extra run gcc clean $(CHECKS)

# WSL2 adds the Windows folders (/mnt/c/...) to PATH, and on every link
# gcc looks for its helper programs in each of them, which makes the
# checks about 7 times slower. So the commands this Makefile runs (the
# checker too) get PATH without the folders under /mnt/. Where PATH has
# none (Docker, a Linux machine), nothing changes.
ifneq ($(findstring :/mnt/,:$(PATH)),)
export PATH := $(shell printf '%s\n' "$$PATH" | tr ':' '\n' | grep -v '^/mnt/' | paste -sd: -)
endif
