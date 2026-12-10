# Makefile for labs/uart: a polled driver for the board's UART, and an echo
# program that uses it (Part 29). The images run on the board in the
# browser (BoardRunner on the course page): nothing here runs them.
#
#   make             build echo.text.bin and echo.data.bin
#   make asm         uart_putc() and uart_getc() as gcc compiles them at -O2
#   make test-frame  frame.c on your own computer, with the sanitizers
#   make test-poll   uart_putc() and uart_getc() at -O2 read UART_LSR in their loops
#   make test        both, and the header check
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
-include config.mk
.DEFAULT_GOAL := all

# The Part 17 flags, with zicsr added to -march as for every Part 29 board
# program (labs/_board). This lab uses no CSR instructions.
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

PROG := echo
OBJS := start.o echo.o frame.o uart.o
HEADERS := board.h frame.h uart.h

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

# What gcc makes of uart.c at -O2. -fno-asynchronous-unwind-tables leaves
# out debugger notes (.cfi lines).
uart-O2.s: uart.c board.h uart.h
	$(CC) $(ARCH) -O2 -std=c17 -ffreestanding -fno-asynchronous-unwind-tables -S $< -o $@

asm: uart-O2.s
	@awk -v fn=uart_putc -f tools/showfunc.awk uart-O2.s
	@awk -v fn=uart_getc -f tools/showfunc.awk uart-O2.s

tests/test_frame: tests/test_frame.c frame.c frame.h board.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_frame.c frame.c -o $@

test-frame: tests/test_frame
	@$(TIMEOUT) ./tests/test_frame

test-poll: uart-O2.s
	@bash tests/check-poll.sh

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: board.h, frame.h and uart.h compile together for the board"; \
	else echo "FAIL  headers: board.h, frame.h and uart.h do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

test: tests/test_frame uart-O2.s
	@$(TIMEOUT) ./tests/test_frame; f=$$?; bash tests/check-poll.sh; p=$$?; \
	  $(CHECK_HEADERS); h=$$?; \
	  if [ $$f -eq 0 ] && [ $$p -eq 0 ] && [ $$h -eq 0 ]; then echo "uart: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin uart-O2.s tests/test_frame

.PHONY: all asm test test-frame test-poll test-headers clean
.SECONDARY:
