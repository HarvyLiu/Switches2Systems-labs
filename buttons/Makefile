# Makefile for labs/buttons (Part 29): count presses of BTN0, debounced.
#
# The program is cross-compiled for the course's board with the Part 17
# flags (labs/bare-metal), with zicsr added to -march as in the other
# Part 29 labs. The images run on the board in the browser (BoardRunner on
# the course page): nothing here runs them.
#
#   make                  build buttons.text.bin and buttons.data.bin
#   make dump             objdump -d of main and delay
#   make asm              delay() as gcc compiles it at -O2
#   make test-debounce    debounce.c on your own computer, with the sanitizers
#   make test-volatile    delay() at -O2 loads its counter on every turn
#   make test             both
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
-include config.mk
.DEFAULT_GOAL := all

# The Part 17 flags, with zicsr added to -march (as in every Part 29 lab).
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

PROG := buttons
OBJS := start.o buttons.o debounce.o delay.o
HEADERS := board.h debounce.h delay.h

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

# The instructions of main and delay, as the board runs them.
dump: $(PROG).elf
	@$(OBJDUMP) -d --no-show-raw-insn --disassemble=main $< | sed -n '/^[0-9a-f]* <main>:/,$$p'
	@$(OBJDUMP) -d --no-show-raw-insn --disassemble=delay $< | sed -n '/^[0-9a-f]* <delay>:/,$$p'

# What gcc makes of delay() at -O2. -fno-asynchronous-unwind-tables leaves
# out debugger notes (.cfi lines).
delay-O2.s: delay.c delay.h
	$(CC) $(ARCH) -O2 -std=c17 -ffreestanding -fno-asynchronous-unwind-tables -S $< -o $@

asm: delay-O2.s
	@awk -v fn=delay -f tools/showfunc.awk delay-O2.s

tests/test_debounce: tests/test_debounce.c debounce.c debounce.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_debounce.c debounce.c -o $@

test-debounce: tests/test_debounce
	@$(TIMEOUT) ./tests/test_debounce

test-volatile: delay-O2.s
	@bash tests/check-volatile.sh

test: tests/test_debounce delay-O2.s
	@$(TIMEOUT) ./tests/test_debounce; d=$$?; bash tests/check-volatile.sh; v=$$?; \
	  if [ $$d -eq 0 ] && [ $$v -eq 0 ]; then echo "buttons: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin delay-O2.s tests/test_debounce

.PHONY: all dump asm test test-debounce test-volatile clean
.SECONDARY:
