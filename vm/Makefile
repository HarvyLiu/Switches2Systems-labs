# Makefile for Part 38: s2walk, a tree-walk interpreter, and s2vm, a
# bytecode VM, for s2cc's language.
#
#   make                          build ./s2walk and ./s2vm (host C, with ASan and UBSan)
#   make check-walk-expr          tree-walk:   s2walk on expressions
#   make check-walk               tree-walk:   the whole language, and RV32's rules (tests/rv32)
#   make check-chunk              vm-bytecode: chunk.c's dynamic arrays
#   make check-disasm             vm-bytecode: the disassembler (s2vm -d) on tests/bytecode
#   make check-dispatch           vm-dispatch: the VM runs tests/bytecode (s2vm, -c, -T)
#   make check-compile-expr       vm-project:  s2vm compiles expressions
#   make check-compile            vm-project:  variables, if, && and ||, loops
#   make check-compile-functions  vm-project:  functions and calls
#   make check-limits             vm-project:  what the bytecode cannot hold is refused
#   make test                     every checkpoint in order; stops at the first that fails
#                                 (each check-... also runs the ones before it first)
#   make extra                    tests/extra: s2cc's behavior, not C's; not part of make test
#   make compare F=prog.c         run prog.c four ways (s2walk, s2vm, your s2cc's code and
#                                 gcc -O0's on your emulator) and print what each counted
#   make compare                  the same for every program in tests/bench
#   make clean
#
# The front end is yours from Part 37: lex.c, parse.c, resolve.c, util.c,
# cc.h and util.h, compiled from the folder of S2CC (../compiler), not
# copied. make compare also runs your s2cc ($(S2CC)), your emulator
# ($(EMU), with the -c you add in vm-project) and the Part 37 tests' rt
# files. Say where they are with make test S2CC=path, or in a file called
# config.mk next to this Makefile, with lines such as
#   S2CC = ../compiler/s2cc
#   EMU = ../emu/emu

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O1 -Werror=implicit-function-declaration
# Without -fno-sanitize-recover, a UBSan error would still let a tool exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

CROSS ?= riscv64-unknown-elf-
EMU   ?= ../emu/emu
S2CC  ?= ../compiler/s2cc
-include config.mk
COMPILER ?= $(patsubst %/,%,$(dir $(S2CC)))
CTESTS   ?= $(COMPILER)/tests
export CROSS EMU S2CC COMPILER CTESTS

FRONT_FILES := cc.h util.h util.c lex.c parse.c resolve.c
FRONT_WANT  := $(addprefix $(COMPILER)/,$(FRONT_FILES))
MISSING     := $(filter-out $(wildcard $(FRONT_WANT)),$(FRONT_WANT))
NOFRONT     := s2walk and s2vm are built from your Part 37 front end, but $(COMPILER) has no $(notdir $(MISSING)): finish labs/compiler first, or say where it is (make test S2CC=path/to/s2cc)

FRONT := $(addprefix $(COMPILER)/,util.c lex.c parse.c resolve.c)
HDRS  := vm.h rv32.h $(COMPILER)/cc.h $(COMPILER)/util.h
INC   := -I. -I$(COMPILER)

WALK_SRCS := walk_main.c walk.c program.c
VM_SRCS   := vm_main.c chunk.c debug.c vm.c compile.c bcload.c program.c

CHECKS := check-walk-expr check-walk check-chunk check-disasm check-dispatch \
          check-compile-expr check-compile check-compile-functions check-limits

ifneq ($(MISSING),)

all:
	@echo "Next: $(NOFRONT)"

test extra compare $(CHECKS) s2walk s2vm:
	@echo "FAIL  setup: $(NOFRONT)"
	@exit 1

else

all: s2walk s2vm

s2walk: $(WALK_SRCS) $(FRONT) $(HDRS)
	$(CC) $(CFLAGS) $(INC) $(SANFLAGS) -o $@ $(WALK_SRCS) $(FRONT)

s2vm: $(VM_SRCS) $(FRONT) $(HDRS)
	$(CC) $(CFLAGS) $(INC) $(SANFLAGS) -o $@ $(VM_SRCS) $(FRONT)

build/chunk_test: tests/chunk/chunk_test.c chunk.c $(HDRS)
	@mkdir -p build
	$(CC) $(CFLAGS) $(INC) $(SANFLAGS) -o $@ tests/chunk/chunk_test.c chunk.c

build/front: check/front.c $(FRONT) $(COMPILER)/cc.h $(COMPILER)/util.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(INC) $(SANFLAGS) -o $@ check/front.c $(FRONT)

$(CHECKS): check-%: s2walk s2vm build/chunk_test build/front
	@sh check/run.sh $*

test: s2walk s2vm build/chunk_test build/front
	@sh check/run.sh all

extra: s2walk s2vm build/chunk_test build/front
	@sh check/run.sh extra

compare: s2walk s2vm
	@sh check/compare.sh $(F)

endif

clean:
	rm -rf s2walk s2vm build

.PHONY: all test extra compare clean $(CHECKS)

# WSL2 adds the Windows folders (/mnt/c/...) to PATH, and on every link
# gcc looks for its helper programs in each of them, which makes the
# checks much slower. So the commands this Makefile runs (the checker
# too) get PATH without the folders under /mnt/. Where PATH has none
# (Docker, a Linux machine), nothing changes.
ifneq ($(findstring :/mnt/,:$(PATH)),)
export PATH := $(shell printf '%s\n' "$$PATH" | tr ':' '\n' | grep -v '^/mnt/' | paste -sd: -)
endif
