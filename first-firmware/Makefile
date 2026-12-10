# Makefile for labs/first-firmware: your first firmware for the ESP32-C3
# (Part 30). It is cross-compiled for the chip (RV32IMC with Zicsr) with the
# course's RISC-V gcc, linked with start.s and ram.ld, and turned into an
# image the chip's ROM bootloader loads with `esptool elf2image`. You run
# blink.bin on Wokwi with diagram.json (or flash it to a board): nothing
# here runs it.
#
#   make                  build blink.bin
#   make test-pins        pins.c on your own computer, with the sanitizers (checkpoints 1-2)
#   make test-route       route.c on your own computer, with the sanitizers (checkpoints 3-4)
#   make test-headers     the headers compile together for the chip
#   make test             all three
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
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

# The host tests run on this computer, with the sanitizers, and are stopped
# if they run longer than TIMEOUT (a loop that never ends fails, not hangs).
HOSTCC     ?= gcc
HOSTCFLAGS := -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
TIMEOUT    ?= timeout 10

# The program: blink.bin, built from these objects (start.o first).
PROG    := blink
OBJS    := start.o blink.o pins.o route.o systimer.o uart0.o wdt.o
HEADERS := c3.h wdt.h uart0.h systimer.h pins.h route.h

all: $(PROG).bin

%.o: %.s
	$(CC) $(ARCH) -c $< -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

$(PROG).elf: $(OBJS) ram.ld
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

# The image the ROM bootloader loads: a header, then each part of the
# program with the address it goes to, then a checksum and a SHA-256.
$(PROG).bin: $(PROG).elf
	$(ESPTOOL) --chip esp32c3 elf2image -o $@ $<

tests/test_pins: tests/test_pins.c pins.c pins.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_pins.c pins.c -o $@

# route.c, built for this computer: tests/test_route.c puts memory at the
# register addresses and reads back what route.c wrote there.
tests/test_route: tests/test_route.c route.c pins.c c3.h pins.h route.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_route.c route.c pins.c -o $@

test-pins: tests/test_pins
	@$(TIMEOUT) ./tests/test_pins

test-route: tests/test_route
	@$(TIMEOUT) ./tests/test_route

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: c3.h and the lab's headers compile together for the chip"; \
	else echo "FAIL  headers: the headers do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

test: tests/test_pins tests/test_route
	@$(TIMEOUT) ./tests/test_pins; p=$$?; $(TIMEOUT) ./tests/test_route; r=$$?; $(CHECK_HEADERS); h=$$?; \
	  if [ $$p -eq 0 ] && [ $$r -eq 0 ] && [ $$h -eq 0 ]; then \
	    echo "first-firmware: all tests pass. Now run blink.bin on Wokwi with diagram.json."; \
	  else exit 1; fi

clean:
	rm -f *.o *.elf *.bin tests/test_pins tests/test_route

.PHONY: all test test-pins test-route test-headers clean
.SECONDARY:
