# Makefile for Part 17: C with no operating system.
#
# Every program here is cross-compiled for 32-bit RISC-V (RV32IM) with the
# course's pinned compiler, linked with link.ld, started by start.s, and
# turned into the two image files your Part 16 emulator loads:
#   NAME.text.bin  the code, loaded at 0x00010000
#   NAME.data.bin  .rodata then .data, loaded at 0x00020000
# The programs: hello, answer, memtest, primes and sprite.
#
#   make                  build every program (NAME.elf, NAME.map, the images)
#   make asm              stars(), hi() and get_key() from console.c, as gcc
#                         compiles them at -O0 and at -O2
#                         (other functions: make asm FUNCS="put_hex")
#   make dump             disassembly and symbols of hello.elf
#                         (another program: make dump PROG=primes)
#   make run              run hello on your emulator (make run PROG=primes)
#   make hello-nomem      link hello without mem.c, to see the error
#
#   make test-mmio        mmio-from-c:     volatile device pointers
#   make test-sections    sections-linker: link.ld puts everything in place
#   make test-startup     startup:         start.s, mem.c and the exit device
#   make test-project     emu-project:     primes and the sprite
#   make test             all four
#   make clean
#
# Your emulator: the tests that run programs call
#   $(EMU) NAME.text.bin NAME.data.bin NAME.screen.bin
# It prints the console on standard output, writes the screen to the third
# file, and exits with the code the program stored to EXIT. Say where it is
# with make test EMU=path, or put a line such as
#   EMU = ../emu/emu
# into a file called config.mk next to this Makefile.

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
NM      := $(CROSS)nm

EMU      ?= ../emu/emu
EMU_DEPS ?=
PROG     ?= hello
FUNCS    ?= stars hi get_key
-include config.mk
.DEFAULT_GOAL := all

# The pinned flags (the cross-compile chapter): RV32IM, no operating
# system, no C library. libgcc (-lgcc) supplies helpers that RV32IM has no
# instruction for, such as __udivdi3 for 64-bit division.
ARCH    := -march=rv32im -mabi=ilp32
OPT     ?= -O2
CFLAGS  := $(ARCH) $(OPT) -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T link.ld
LDLIBS  := -lgcc

PROGRAMS := hello answer memtest primes sprite
COMMON   := start.o console.o mem.o
IMAGES   := $(foreach p,$(PROGRAMS),$(p).text.bin $(p).data.bin)

all: $(IMAGES)

start.o: start.s
	$(CC) $(ARCH) -c $< -o $@

%.o: %.c console.h
	$(CC) $(CFLAGS) -c $< -o $@

# Link one program. -Wl,-Map writes the map file: where every section and
# every symbol landed.
%.elf: %.o $(COMMON) link.ld
	$(CC) $(LDFLAGS) -Wl,-Map=$*.map $(COMMON) $*.o $(LDLIBS) -o $@

# The image files. .bss is in neither file, so start.s must zero it.
%.text.bin: %.elf
	$(OBJCOPY) -O binary -j .text $< $@

%.data.bin: %.elf
	$(OBJCOPY) -O binary -j .rodata -j .data $< $@

# What the compiler makes of console.c, without and with optimization.
# -fno-asynchronous-unwind-tables leaves out debugger notes (.cfi lines).
ASMFLAGS := $(ARCH) -ffreestanding -fno-asynchronous-unwind-tables

console-O0.s: console.c console.h
	$(CC) $(ASMFLAGS) -O0 -S $< -o $@

console-O2.s: console.c console.h
	$(CC) $(ASMFLAGS) -O2 -S $< -o $@

asm: console-O0.s console-O2.s
	@for f in console-O0.s console-O2.s; do \
	  for fn in $(FUNCS); do \
	    echo "--- $$fn in $$f"; \
	    awk -v fn=$$fn -f tools/showfunc.awk $$f; \
	  done; \
	done

dump: $(PROG).elf
	$(OBJDUMP) -d $<
	$(NM) -n $<

run: $(PROG).text.bin $(PROG).data.bin $(EMU_DEPS)
	@echo "$(EMU) $(PROG).text.bin $(PROG).data.bin $(PROG).screen.bin"
	@$(EMU) $(PROG).text.bin $(PROG).data.bin $(PROG).screen.bin; \
	  echo "exit status: $$?"

# Link hello without mem.o. --no-relax keeps every call as the compiler
# made it, so ld names the right line in its error.
hello-nomem: hello.o start.o console.o link.ld
	$(CC) $(LDFLAGS) -Wl,--no-relax start.o console.o hello.o $(LDLIBS) -o $@.elf

TEST = CROSS='$(CROSS)' EMU='$(EMU)' bash tests/check.sh

test-mmio: console-O2.s
	@$(TEST) mmio

test-sections: hello.elf hello.text.bin hello.data.bin
	@$(TEST) sections

test-startup: $(IMAGES) $(EMU_DEPS)
	@$(TEST) startup

test-project: $(IMAGES) $(EMU_DEPS)
	@$(TEST) project

test: console-O2.s $(IMAGES) $(EMU_DEPS)
	@$(TEST) mmio sections startup project

clean:
	rm -f *.o *.elf *.map *.bin console-O0.s console-O2.s $(EXTRA_CLEAN)

.PHONY: all asm dump run hello-nomem test test-mmio test-sections \
  test-startup test-project clean
.SECONDARY:
