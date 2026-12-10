# Makefile for the Part 35 project: C meets assembly.
#
# Your calls.s is assembled and linked with C (tests/test.c, tests/cside.c,
# demo.c) and your Part 17 startup files, with the course's pinned
# compiler, into programs for your emulator. Everything make builds goes
# into build/.
#
# First copy three files from your labs/bare-metal (Part 17), which this
# folder does not have:
#   cp ../bare-metal/link.ld ../bare-metal/start.s ../bare-metal/console.c .
#
#   make              build every program into build/
#   make run          build/demo on your emulator: what each function returns
#   make relocs       the relocation entries in build/calls.o, and what the
#                     linker made of three of them in build/test.elf
#
#   make test-cp1     checkpoint 1: C calls assembly (sum_words, mul_wide, sum9)
#   make test-cp2     checkpoint 2: assembly calls C (sum_squares, map_ints)
#   make test-cp3     checkpoint 3: data by name (get_scale, bump_count,
#                     asm_primes) and your answers in relocs.txt
#   make test         all three
#   make clean
#
# Your emulator: the tests call
#   $(EMU) -n 5000000 build/NAME.text.bin build/NAME.data.bin
# or, with LOAD=elf (your ELF loader from the loading chapter),
#   $(EMU) -n 5000000 build/NAME.elf
# Say where it is with make test EMU=path, or put a line such as
#   EMU = ../emu/emu
# into a file called config.mk next to this Makefile (LOAD = elf too).

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump

EMU      ?= ../emu/emu
EMU_DEPS ?=
LOAD     ?= flat
LOADS    ?= $(LOAD)
-include config.mk
.DEFAULT_GOAL := all

# Part 17's flags: RV32IM, no operating system, no C library.
ARCH    := -march=rv32im -mabi=ilp32
CFLAGS  := $(ARCH) -O2 -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T link.ld
LDLIBS  := -lgcc

PART17  := link.ld start.s console.c
MISSING := $(filter-out $(wildcard $(PART17)),$(PART17))

ifneq ($(MISSING),)

COPY := copy link.ld, start.s and console.c from your labs/bare-metal (missing here: $(MISSING))

all:
	@echo "Nothing built yet: $(COPY):"
	@echo "  cp ../bare-metal/link.ld ../bare-metal/start.s ../bare-metal/console.c ."

test test-cp1 test-cp2 test-cp3 run relocs:
	@echo "FAIL  setup: $(COPY):"
	@echo "  cp ../bare-metal/link.ld ../bare-metal/start.s ../bare-metal/console.c ."
	@exit 1

else

PROGRAMS := test cp1 cp2 cp3 demo
COMMON   := build/start.o build/console.o build/mem.o build/harness.o build/cside.o build/calls.o
IMAGES   := $(foreach p,$(PROGRAMS),build/$(p).elf build/$(p).text.bin build/$(p).data.bin)

all: $(IMAGES)

build:
	mkdir -p build

build/%.o: %.s | build
	$(CC) $(ARCH) -c $< -o $@

build/harness.o: tests/harness.s | build
	$(CC) $(ARCH) -c $< -o $@

build/%.o: %.c console.h calls.h | build
	$(CC) $(CFLAGS) -c $< -o $@

# -fno-toplevel-reorder: keep scale_pad before scale (tests/cside.c).
build/cside.o: tests/cside.c calls.h | build
	$(CC) $(CFLAGS) -fno-toplevel-reorder -c $< -o $@

# tests/test.c four times: all the checks (CP=0), or one checkpoint's.
build/test.o: tests/test.c console.h calls.h | build
	$(CC) $(CFLAGS) -DCP=0 -c $< -o $@
build/cp%.o: tests/test.c console.h calls.h | build
	$(CC) $(CFLAGS) -DCP=$* -c $< -o $@

# Link one program; -Wl,-Map writes its map file.
build/%.elf: build/%.o $(COMMON) link.ld
	$(CC) $(LDFLAGS) -Wl,-Map=build/$*.map $(COMMON) $< $(LDLIBS) -o $@

# The image files, as in Part 17.
build/%.text.bin: build/%.elf
	$(OBJCOPY) -O binary -j .text $< $@

build/%.data.bin: build/%.elf
	$(OBJCOPY) -O binary -j .rodata -j .data $< $@

ifeq ($(LOAD),elf)
RUN_FILES = build/demo.elf
else
RUN_FILES = build/demo.text.bin build/demo.data.bin
endif

run: $(IMAGES) $(EMU_DEPS)
	@echo "$(EMU) $(RUN_FILES)"
	@$(EMU) $(RUN_FILES); echo "exit status: $$?"

relocs: $(IMAGES)
	@echo "== the relocation entries in build/calls.o (objdump -r)"
	@$(OBJDUMP) -r build/calls.o | sed '1,/^OFFSET/d'
	@echo "== sum_squares, get_scale and bump_count in build/test.elf (objdump -d)"
	@$(OBJDUMP) -d build/test.elf | awk '/^[0-9a-f]+ <(sum_squares|get_scale|bump_count)>:/,/^$$/'

TEST = for l in $(LOADS); do \
	  [ "$(words $(LOADS))" = 1 ] || echo "-- LOAD=$$l"; \
	  TARGET='make $@' CROSS='$(CROSS)' EMU='$(EMU)' LOAD=$$l bash tests/check.sh $(1) || exit 1; \
	done

test-cp1: $(IMAGES) $(EMU_DEPS)
	@$(call TEST,cp1)

test-cp2: $(IMAGES) $(EMU_DEPS)
	@$(call TEST,cp2)

test-cp3: $(IMAGES) $(EMU_DEPS)
	@$(call TEST,cp3 relocs)

test: $(IMAGES) $(EMU_DEPS)
	@$(call TEST,test relocs)

endif

clean:
	rm -rf build $(EXTRA_CLEAN)

.PHONY: all run relocs test test-cp1 test-cp2 test-cp3 clean
.SECONDARY:
