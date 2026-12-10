# Makefile for labs/real-chip (chapter real-chip, Part 30).
#
# The chip program is irq.c, the course's interrupt demo for the ESP32-C3
# (RV32IMC with Zicsr), with odd.s and the Part 30 startup files. make
# builds irq.elf with the course's RISC-V gcc; turning it into an image the
# chip's ROM loads needs esptool, which the next chapter installs
# (make bin). Your work is insn.c, which runs on your own computer.
#
#   make              build irq.elf and irq.text.bin (its machine code)
#   make sizes        sum.c built for rv32im and for rv32imc, and their sizes
#   make dump         objdump -d of both builds of sum.c
#   make count        count_insns on irq.text.bin, next to objdump's count
#   make test         the three checkpoints, with the sanitizers
#   make bin          irq.bin (needs esptool, from the next chapter)
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size
ESPTOOL ?= esptool
-include config.mk
.DEFAULT_GOAL := all

# The ESP32-C3's CPU is RV32IMC with Zicsr: c adds the 16-bit compressed
# instructions, and zicsr the CSR instructions (csrr, csrw) start.s uses.
ARCH    := -march=rv32imc_zicsr -mabi=ilp32
OPT     ?= -O2
CFLAGS  := $(ARCH) $(OPT) -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T ram.ld
LDLIBS  := -lgcc

# The host programs run on this computer, with the sanitizers, and are
# stopped if they run longer than TIMEOUT (a loop that never ends fails).
HOSTCC     ?= gcc
HOSTCFLAGS := -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
TIMEOUT    ?= timeout 10

# start.o first, then the others in name order (as the course's own build
# of this demo links them, so the same sources give the same program).
PROG    := irq
OBJS    := start.o odd.o irq.o systimer.o uart0.o wdt.o
HEADERS := c3.h wdt.h uart0.h systimer.h

all: $(PROG).elf $(PROG).text.bin

%.o: %.s
	$(CC) $(ARCH) -c $< -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

$(PROG).elf: $(OBJS) ram.ld
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

# Only the machine code: the .text section's bytes, nothing else.
$(PROG).text.bin: $(PROG).elf
	$(OBJCOPY) -O binary -j .text $< $@

# objdump -d's count of 16-bit and 32-bit instructions in .text: an
# instruction's hex is 4 digits (16-bit) or 8 digits (32-bit). objdump
# prints a run of zero bytes as ..., but a lone 0000 as .insn 2, 0x: that
# is padding too, so it is not counted.
OBJDUMP_COUNT = $(OBJDUMP) -d -j .text $(PROG).elf | \
	awk -F'\t' '/^ *[0-9a-f]+:\t/ { gsub(/ /, "", $$2); if ($$2 ~ /^0+$$/) next; if (length($$2) == 4) a++; else if (length($$2) == 8) b++ } \
	END { print a + 0, b + 0 }'

sum-rv32im.o: sum.c
	$(CC) -march=rv32im -mabi=ilp32 $(OPT) -c $< -o $@

sum-rv32imc.o: sum.c
	$(CC) -march=rv32imc -mabi=ilp32 $(OPT) -c $< -o $@

sizes: sum-rv32im.o sum-rv32imc.o
	$(SIZE) sum-rv32im.o sum-rv32imc.o

dump: sum-rv32im.o sum-rv32imc.o
	$(OBJDUMP) -d sum-rv32im.o sum-rv32imc.o

count-tool: count.c insn.c insn.h
	$(HOSTCC) $(HOSTCFLAGS) count.c insn.c -o $@

count: count-tool $(PROG).text.bin
	@$(TIMEOUT) ./count-tool $(PROG).text.bin
	@set -- $$($(OBJDUMP_COUNT)); echo "objdump -d:  $$1 16-bit, $$2 32-bit"

tests/test_insn: tests/test_insn.c insn.c insn.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_insn.c insn.c -o $@

test: tests/test_insn $(PROG).text.bin
	@set -- $$($(OBJDUMP_COUNT)); \
	  if $(TIMEOUT) ./tests/test_insn $(PROG).text.bin $$1 $$2; then echo "real-chip: all tests pass."; else exit 1; fi

# The image the ROM bootloader loads (esptool comes in the next chapter).
bin: $(PROG).bin

$(PROG).bin: $(PROG).elf
	$(ESPTOOL) --chip esp32c3 elf2image -o $@ $<

clean:
	rm -f *.o *.elf *.bin count-tool tests/test_insn

.PHONY: all sizes dump count test bin clean
.SECONDARY:
