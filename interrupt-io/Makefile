# Makefile for labs/interrupt-io (Part 29): an interrupt-driven echo and
# press counter on the board.
#
# The program is cross-compiled for the course's board with the Part 17
# flags (labs/bare-metal), with zicsr added to -march as in Part 19
# (labs/device-interrupts), and linked with start.s and link.ld from
# Part 17 and trap.s from Part 19. The images run on the board in the
# browser (BoardRunner on the course page): nothing here runs them.
#
#   make                  build io.text.bin and io.data.bin
#   make asm              main as gcc compiles it at -O2
#   make test-ring        ring.c on your own computer, with the sanitizers
#   make test-debounce    debounce.c on your own computer, with the sanitizers
#   make test-gap         main switches interrupts off around its check and the wfi
#   make test             all three
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
-include config.mk
.DEFAULT_GOAL := all

# The Part 17 flags, with zicsr added to -march: csrr, csrw, csrs and csrc
# are the Zicsr extension (csr.h), which plain rv32im does not include.
ARCH    := -march=rv32im_zicsr -mabi=ilp32
OPT     ?= -O2
CFLAGS  := $(ARCH) $(OPT) -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T link.ld
LDLIBS  := -lgcc

# The host tests run on this computer, with the sanitizers, and are stopped
# if they run longer than TIMEOUT (a loop that never ends fails, not hangs).
HOSTCC     ?= gcc
HOSTCFLAGS := -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
TIMEOUT    ?= timeout 10

PROG := io
OBJS := start.o trap.o io.o ring.o debounce.o
HEADERS := board.h csr.h debounce.h ring.h uart.h

all: $(PROG).text.bin $(PROG).data.bin

%.o: %.s
	$(CC) $(ARCH) -c $< -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

$(PROG).elf: $(OBJS) link.ld
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

# The program image: two raw files, as in Part 17.
$(PROG).text.bin: $(PROG).elf
	$(OBJCOPY) -O binary -j .text $< $@

$(PROG).data.bin: $(PROG).elf
	$(OBJCOPY) -O binary -j .rodata -j .data $< $@

# What gcc makes of io.c at -O2. -fno-asynchronous-unwind-tables leaves
# out debugger notes (.cfi lines); make asm also leaves out the # lines
# gcc puts around each csr.h instruction.
io-O2.s: io.c $(HEADERS)
	$(CC) $(ARCH) -O2 -std=c17 -ffreestanding -fno-asynchronous-unwind-tables -S $< -o $@

asm: io-O2.s
	@awk -v fn=main -f tools/showfunc.awk io-O2.s | grep -v '^[[:space:]]*#'

tests/test_ring: tests/test_ring.c ring.c ring.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_ring.c ring.c -o $@

tests/test_debounce: tests/test_debounce.c debounce.c debounce.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_debounce.c debounce.c -o $@

test-ring: tests/test_ring
	@$(TIMEOUT) ./tests/test_ring

test-debounce: tests/test_debounce
	@$(TIMEOUT) ./tests/test_debounce

test-gap: io-O2.s
	@bash tests/check-gap.sh

test: tests/test_ring tests/test_debounce io-O2.s
	@$(TIMEOUT) ./tests/test_ring; r=$$?; $(TIMEOUT) ./tests/test_debounce; d=$$?; \
	  bash tests/check-gap.sh; g=$$?; \
	  if [ $$r -eq 0 ] && [ $$d -eq 0 ] && [ $$g -eq 0 ]; then echo "interrupt-io: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin io-O2.s tests/test_ring tests/test_debounce

.PHONY: all asm test test-ring test-debounce test-gap clean
.SECONDARY:
