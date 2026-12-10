# Makefile for Part 25: Rust with no operating system, on your own emulator.
#
# The programs in src/bin/ (hello and oops) are no_std Rust, built by cargo
# for the course machine (the target riscv32im-unknown-none-elf, set in
# .cargo/config.toml), linked with link.ld, started by start.s, and turned
# into the two image files your emulator loads, as in Part 17:
#   NAME.text.bin  the code, loaded at 0x00010000
#   NAME.data.bin  .rodata then .data, loaded at 0x00020000
#
#   make           build both programs (cargo build --release) and their images
#   make run       run hello on your emulator (make run PROG=oops)
#   make dump      disassembly and symbols of hello (make dump PROG=oops)
#   make debug     the debug build too (cargo build), to compare with release
#   make part17    copy your own link.ld and start.s from ../bare-metal
#                  (another folder: make part17 BARE=path)
#   make test      the checks: both programs on your emulator
#   make clean
#
# Your emulator: the checks call
#   $(EMU) NAME.text.bin NAME.data.bin
# as the bare-metal lab does. Say where it is with make test EMU=path, or
# put a line such as
#   EMU = ../emu/emu
# into a file called config.mk next to this Makefile.

CROSS   ?= riscv64-unknown-elf-
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
NM      := $(CROSS)nm

EMU      ?= ../emu/emu
EMU_DEPS ?=
BARE     ?= ../bare-metal
PROG     ?= hello
-include config.mk
.DEFAULT_GOAL := all

# Where cargo puts a release build for the course machine.
OUT      := target/riscv32im-unknown-none-elf/release
PROGRAMS := hello oops
IMAGES   := $(foreach p,$(PROGRAMS),$(p).text.bin $(p).data.bin)

all: $(IMAGES)

# cargo decides for itself what to rebuild, so make always asks it.
build:
	+cargo build --release

# The image files, with the two objcopy lines of Part 17. .bss is in
# neither file, so start.s must zero it.
%.text.bin: build
	$(OBJCOPY) -O binary -j .text $(OUT)/$* $@

%.data.bin: build
	$(OBJCOPY) -O binary -j .rodata -j .data $(OUT)/$* $@

run: $(PROG).text.bin $(PROG).data.bin $(EMU_DEPS)
	@echo "$(EMU) $(PROG).text.bin $(PROG).data.bin"
	@$(EMU) $(PROG).text.bin $(PROG).data.bin; \
	  echo "exit status: $$?"

dump: build
	$(OBJDUMP) -d $(OUT)/$(PROG)
	$(NM) -n $(OUT)/$(PROG)

debug:
	+cargo build

part17:
	cp $(BARE)/link.ld $(BARE)/start.s .

# cargo's tests need the test crate, which this target does not have, so
# every part of this package says test = false (Cargo.toml) and cargo test
# finds nothing to build or run. The checks are tests/check.sh.
test: $(IMAGES) $(EMU_DEPS)
	+cargo test --no-run
	+timeout 60 cargo test
	@CROSS='$(CROSS)' EMU='$(EMU)' BARE='$(BARE)' bash tests/check.sh

clean:
	+cargo clean
	rm -f *.bin $(EXTRA_CLEAN)

.PHONY: all build run dump debug part17 test clean
