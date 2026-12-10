# Makefile for device-interrupts (Part 19): keys with the key interrupt.
#
# keys.c, ring.c and trap.s are cross-compiled for the course machine and
# linked with link.ld and start.s, the finished ones from Part 17. The
# images run in the browser simulator on the course page: your own
# emulator (Parts 16 and 17) has no traps yet (the next chapter adds them).
#
#   make                  build keys.text.bin and keys.data.bin
#   make asm              spin() from tests/spin.c (main's wait loop without
#                         the wfi) as gcc compiles it at -O2
#   make no-zicsr         compile keys.c without zicsr, to see the error
#   make test-ring        ring.c on your own computer, with the sanitizers
#   make test-volatile    spin() at -O2 loads the ring again on every turn
#   make test             both
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
-include config.mk
.DEFAULT_GOAL := all

# The Part 17 flags, with zicsr added to -march: csrr, csrw and csrs are
# the Zicsr extension, which plain rv32im does not include.
ARCH    := -march=rv32im_zicsr -mabi=ilp32
OPT     ?= -O2
CFLAGS  := $(ARCH) $(OPT) -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T link.ld
LDLIBS  := -lgcc

# The tests of ring.c run on this computer, with the sanitizers.
HOSTCC     ?= gcc
HOSTCFLAGS := -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=undefined

OBJS := start.o trap.o keys.o ring.o

all: keys.text.bin keys.data.bin

%.o: %.s
	$(CC) $(ARCH) -c $< -o $@

%.o: %.c csr.h ring.h
	$(CC) $(CFLAGS) -c $< -o $@

keys.elf: $(OBJS) link.ld
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

keys.text.bin: keys.elf
	$(OBJCOPY) -O binary -j .text $< $@

keys.data.bin: keys.elf
	$(OBJCOPY) -O binary -j .rodata -j .data $< $@

# What gcc makes of the wait loop at -O2. -fno-asynchronous-unwind-tables
# leaves out debugger notes (.cfi lines).
spin-O2.s: tests/spin.c ring.h
	$(CC) $(ARCH) -O2 -std=c17 -ffreestanding -fno-asynchronous-unwind-tables -S $< -o $@

asm: spin-O2.s
	@awk -v fn=spin -f tools/showfunc.awk spin-O2.s

no-zicsr:
	$(CC) -march=rv32im -mabi=ilp32 -O2 -std=c17 -ffreestanding -c keys.c -o /dev/null

tests/test_ring: tests/test_ring.c ring.c ring.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_ring.c ring.c -o $@

test-ring: tests/test_ring
	@./tests/test_ring

test-volatile: spin-O2.s
	@bash tests/check-volatile.sh

test: tests/test_ring spin-O2.s
	@./tests/test_ring; r=$$?; bash tests/check-volatile.sh; v=$$?; \
	  if [ $$r -eq 0 ] && [ $$v -eq 0 ]; then echo "device-interrupts: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin spin-O2.s tests/test_ring

.PHONY: all asm no-zicsr test test-ring test-volatile clean
.SECONDARY:
