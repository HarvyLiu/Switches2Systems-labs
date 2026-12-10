# Makefile for labs/gpio: blink LED0 on the course's board (Part 29).
#
# The program is cross-compiled for the board with the Part 17 flags
# (labs/bare-metal), with zicsr added to -march as in Part 19, and linked
# with start.s and link.ld from Part 17. The two image files run on the
# board in the browser (BoardRunner on the course page): nothing here runs
# them.
#
#   make                  build blink.text.bin and blink.data.bin
#   make OPT=-O0          the same at -O0 (run make clean first)
#   make dump             objdump -d of main, with_pin_toggled and delay
#   make asm              delay() as gcc compiles it at -O2
#   make test-pins        pins.c on your own computer, with the sanitizers
#   make test-volatile    delay() at -O2 still loads its counter on every turn
#   make test             both
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
-include config.mk
.DEFAULT_GOAL := all

# The Part 17 flags, with zicsr added to -march (the board's other labs
# use csrr and csrw; this one builds the same way).
ARCH    := -march=rv32im_zicsr -mabi=ilp32
OPT     ?= -O2
CFLAGS  := $(ARCH) $(OPT) -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T link.ld
LDLIBS  := -lgcc

# The host test runs on this computer, with the sanitizers, and is stopped
# if it runs longer than TIMEOUT (a loop that never ends fails, not hangs).
HOSTCC     ?= gcc
HOSTCFLAGS := -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
TIMEOUT    ?= timeout 10

PROG := blink
OBJS := start.o blink.o pins.o delay.o
HEADERS := board.h delay.h pins.h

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

# main and the two functions its loop calls, as the board runs them: one
# instruction per microsecond (course design).
dump: $(PROG).elf
	@$(OBJDUMP) -d --no-show-raw-insn --disassemble=main $< | sed -n '/^[0-9a-f]* <main>:/,$$p'
	@$(OBJDUMP) -d --no-show-raw-insn --disassemble=with_pin_toggled $< | sed -n '/^[0-9a-f]* <with_pin_toggled>:/,$$p'
	@$(OBJDUMP) -d --no-show-raw-insn --disassemble=delay $< | sed -n '/^[0-9a-f]* <delay>:/,$$p'

# What gcc makes of delay() at -O2. -fno-asynchronous-unwind-tables leaves
# out debugger notes (.cfi lines).
delay-O2.s: delay.c delay.h
	$(CC) $(ARCH) -O2 -std=c17 -ffreestanding -fno-asynchronous-unwind-tables -S $< -o $@

asm: delay-O2.s
	@awk -v fn=delay -f tools/showfunc.awk delay-O2.s

tests/test_pins: tests/test_pins.c pins.c pins.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_pins.c pins.c -o $@

test-pins: tests/test_pins
	@$(TIMEOUT) ./tests/test_pins

test-volatile: delay-O2.s
	@bash tests/check-volatile.sh

test: tests/test_pins delay-O2.s
	@$(TIMEOUT) ./tests/test_pins; p=$$?; bash tests/check-volatile.sh; v=$$?; \
	  if [ $$p -eq 0 ] && [ $$v -eq 0 ]; then echo "gpio: all tests pass. Now check blink on the course page."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin delay-O2.s tests/test_pins

.PHONY: all dump asm test test-pins test-volatile clean
.SECONDARY:
