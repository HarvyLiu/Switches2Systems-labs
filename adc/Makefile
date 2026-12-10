# Makefile for labs/adc: read a potentiometer with the ESP32-C3's ADC and
# print the reading in millivolts, using integer math only.
#
# The program is cross-compiled for the ESP32-C3 (RV32IMC with Zicsr) with
# the course's RISC-V gcc, linked with start.s and ram.ld, and turned into
# an image the chip's ROM bootloader loads with `esptool elf2image`. The
# image runs on Wokwi (diagram.json, with "firmwareOffset": "0") or on a
# real board: nothing here runs it.
#
#   make                  build pot.bin
#   make test-adc         adcmath.c on your own computer, with the sanitizers
#   make test-headers     the headers compile together for the chip
#   make test-integers    adcmath.c, compiled for the chip, uses no float or double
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

# The program: PROG.bin, built from these objects: start.o first, then the
# others in name order.
PROG    := pot
OBJS    := start.o adc.o adcmath.o pot.o systimer.o uart0.o wdt.o
HEADERS := c3.h wdt.h uart0.h systimer.h adcmath.h adc.h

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

tests/test_adc: tests/test_adc.c adcmath.c adcmath.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_adc.c adcmath.c -o $@

test-adc: tests/test_adc
	@$(TIMEOUT) ./tests/test_adc

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: c3.h and the lab's headers compile together for the chip"; \
	else echo "FAIL  headers: the headers do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

# The chip has no floating-point instructions, so gcc turns every float or
# double operation into a call to a libgcc helper (__floatsisf, __divsf3,
# __adddf3, ...). An object that calls none of them used integers only.
CHECK_INTEGERS = if $(CC) $(CFLAGS) -c adcmath.c -o tests/adcmath-chip.o && \
	  ! $(CROSS)nm -u tests/adcmath-chip.o | grep -Eq '__[a-z]*(sf|df)'; then \
	  echo "PASS  integers: adcmath.c calls no float or double helpers"; \
	else echo "FAIL  integers: adcmath.c uses float or double (the lab asks for integers only)"; false; fi

test-integers:
	@$(CHECK_INTEGERS)

test: tests/test_adc
	@$(TIMEOUT) ./tests/test_adc; t=$$?; $(CHECK_INTEGERS); i=$$?; $(CHECK_HEADERS); h=$$?; \
	  if [ $$t -eq 0 ] && [ $$i -eq 0 ] && [ $$h -eq 0 ]; then echo "adc: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin tests/test_adc tests/adcmath-chip.o

.PHONY: all test test-adc test-headers test-integers clean
.SECONDARY:
